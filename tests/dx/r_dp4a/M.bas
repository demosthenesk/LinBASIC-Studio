Attribute VB_Name = "M"
' Phase 35 r_dp4a (VB6 oracle VB-TESTS/DEV-35 d1): DirectPlay 4 of DirectX 7 for VB - the objects without a session (connections, addresses,
' DirectPlaySessionData, DirectPlayMessage, the lobby's addresses), the errors before InitializeConnection, then a
' session of TCP/IP on this computer: a host and a client (two DirectPlay4 objects of this program), players,
' groups, messages, the system messages, names, data, the session's description, Close
Public dx As New DirectX7, fo As Integer
Public Const APPG = "{5A3C2B1D-7E6F-4A8B-9C0D-1E2F3A4B5C6D}"
Public HP As Long, CP As Long, GP As Long, GP2 As Long, INSTG As String
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (dst As Any, ByVal src As Long, ByVal n As Long)
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Private Declare Function GetTickCount Lib "kernel32" () As Long
Sub L(t As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, t
    Close #f
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function Nm(ByVal v As Long) As String
    If v = 0 Then
        Nm = "0"
    ElseIf v = HP And HP <> 0 Then
        Nm = "H"
    ElseIf v = CP And CP <> 0 Then
        Nm = "C"
    ElseIf v = GP And GP <> 0 Then
        Nm = "G"
    ElseIf v = GP2 And GP2 <> 0 Then
        Nm = "G2"
    ElseIf Abs(v) < 100000 Then
        Nm = CStr(v)
    Else
        Nm = "x" & Hex(v)
    End If
End Function
Function HexB(b() As Byte, ByVal n As Long) As String
    Dim i As Long, s As String
    For i = 0 To n - 1
        s = s & Right$("0" & Hex(b(i)), 2)
    Next
    HexB = s
End Function
Function Words(b() As Byte, ByVal n As Long) As String
    Dim i As Long, v As Long, s As String
    For i = 0 To n - 4 Step 4
        CopyMemory v, VarPtr(b(i)), 4
        s = s & " " & Nm(v)
    Next
    If n Mod 4 Then s = s & " +" & (n Mod 4)
    Words = s
End Function
Function AddrHex(a As DirectPlayAddress) As String
    Dim p As Long, n As Long, b() As Byte
    On Error Resume Next
    a.GetAddress p, n
    If Err.Number Then AddrHex = "err " & E(): Exit Function
    If n <= 0 Or p = 0 Then AddrHex = n & ":": Exit Function
    ReDim b(n - 1)
    CopyMemory b(0), p, n
    AddrHex = n & ":" & HexB(b, n)
End Function
Function MsgDump(m As DirectPlayMessage) As String
    Dim n As Long, b() As Byte
    On Error Resume Next
    n = m.GetMessageSize
    If n <= 0 Then MsgDump = "size " & n & " " & E(): Exit Function
    ReDim b(n - 1)
    m.GetMessageData b(0)
    MsgDump = "size " & n & " " & E() & " w" & Words(b, n)
End Function
' the messages of a player of p: all that come in ms milliseconds (and 400 ms of quiet after the last one)
Sub Drain(p As DirectPlay4, tag As String, ByVal ms As Long)
    Dim t0 As Long, quiet As Long, m As DirectPlayMessage, f As Long, t As Long, k As Long, got As Boolean
    On Error Resume Next
    t0 = GetTickCount: quiet = t0
    Do
        Set m = Nothing
        f = 0: t = 0
        Set m = p.Receive(f, t, DPRECEIVE_ALL)
        If Err.Number = 0 And Not m Is Nothing Then
            got = True
            If f = 0 Then
                k = m.ReadLong
                L tag & " sys " & k & " to=" & Nm(t) & " " & MsgDump(m) & " " & SysText(m, k)
            Else
                L tag & " msg from=" & Nm(f) & " to=" & Nm(t) & " " & MsgDump(m) & " " & AppText(m)
            End If
            quiet = GetTickCount
        Else
            Err.Clear
            DoEvents
            Sleep 20
        End If
        If GetTickCount - t0 > ms And GetTickCount - quiet > 400 Then Exit Do
    Loop
    If Not got Then L tag & " (none)"
End Sub
Function SysText(m As DirectPlayMessage, ByVal k As Long) As String
    On Error Resume Next
    Select Case k
    Case DPSYS_CHAT
        SysText = "chat=[" & m.ReadSysChatString & "] " & E()
    Case DPSYS_SETPLAYERORGROUPDATA, DPSYS_CREATEPLAYERORGROUP
        SysText = "data=[" & m.ReadSysMsgData & "] " & E()
    End Select
End Function
Function AppText(m As DirectPlayMessage) As String
    On Error Resume Next
    m.MoveToTop
    AppText = "read=" & m.ReadString & "," & m.ReadLong & " " & E()
End Function
Function SdText(sd As DirectPlaySessionData) As String
    Dim s As String, g As String
    On Error Resume Next
    If sd Is Nothing Then SdText = "Nothing": Exit Function
    g = sd.GetGuidInstance
    If INSTG <> "" And g = INSTG Then g = "<inst>" Else If Len(g) = 38 Then g = "<guid " & Len(g) & ">"
    s = "inst=" & g & " app=" & sd.GetGuidApplication & " max=" & sd.GetMaxPlayers & " cur=" & sd.GetCurrentPlayers
    s = s & " name=[" & sd.GetSessionName & "] pw=[" & sd.GetSessionPassword & "] u=" & sd.GetUser1 & "," & sd.GetUser2 & "," & sd.GetUser3 & "," & sd.GetUser4
    s = s & " flags=" & sd.GetFlags & " " & E()
    SdText = s
End Function
Function CapsText(c As DPCAPS) As String
    CapsText = c.lSize & " fl=" & c.lFlags & " buf=" & c.lMaxBufferSize & " q=" & c.lMaxQueueSize & " pl=" & c.lMaxPlayers & " baud=" & c.lHundredBaud & " lat=" & c.lLatency & " loc=" & c.lMaxLocalPlayers & " hdr=" & c.lHeaderLength & " to=" & c.lTimeout
End Function
Sub Players(p As DirectPlay4, tag As String, ByVal g As Long)
    Dim ep As DirectPlayEnumPlayers, i As Long, s As String
    On Error Resume Next
    If g = 0 Then Set ep = p.GetDPEnumPlayers("", 0) Else Set ep = p.GetDPEnumGroupPlayers(g, "", 0)
    s = tag & " " & E() & " n=" & ep.GetCount
    For i = 1 To ep.GetCount
        s = s & " [" & Nm(ep.GetDPID(i)) & " " & ep.GetShortName(i) & "/" & ep.GetLongName(i) & " t=" & ep.GetType(i) & " f=" & ep.GetFlags(i) & "]"
    Next
    L s & " " & E()
End Sub
Sub Groups(p As DirectPlay4, tag As String)
    Dim ep As DirectPlayEnumPlayers, i As Long, s As String
    On Error Resume Next
    Set ep = p.GetDPEnumGroups("", 0)
    s = tag & " " & E() & " n=" & ep.GetCount
    For i = 1 To ep.GetCount
        s = s & " [" & Nm(ep.GetDPID(i)) & " " & ep.GetShortName(i) & "/" & ep.GetLongName(i) & " t=" & ep.GetType(i) & " f=" & ep.GetFlags(i) & "]"
    Next
    L s & " " & E()
End Sub
Function Desc(p As DirectPlay4) As DirectPlaySessionData
    Dim sd As DirectPlaySessionData
    Set sd = p.CreateSessionData
    p.GetSessionDesc sd
    Set Desc = sd
End Function
Function NewMsg(p As DirectPlay4, s As String, ByVal v As Long) As DirectPlayMessage
    Dim m As DirectPlayMessage
    Set m = p.CreateMessage
    m.WriteString s
    m.WriteLong v
    Set NewMsg = m
End Function
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    Close #fo
    On Error Resume Next
    Dim dp As DirectPlay4, dp2 As DirectPlay4, lob As DirectPlayLobby3, ec As DirectPlayEnumConnections
    Dim i As Long, n As Long, s As String, tcp As Long, a As DirectPlayAddress, sd As DirectPlaySessionData
    Dim m As DirectPlayMessage, caps As DPCAPS, es As DirectPlayEnumSessions, sq As DirectPlaySessionData
    Dim la As DirectPlayEnumLocalApplications, v As Long, sh As Integer, by As Byte, sg As Single, db As Double

    ' ---- A: the objects without a session
    Set dp = dx.DirectPlayCreate("")
    L "create " & E() & " " & TypeName(dp)
    Set ec = dp.GetDPEnumConnections("", 0)
    n = ec.GetCount
    L "connections " & E() & " " & n
    For i = 1 To n
        s = ec.GetName(i)
        L "conn " & i & " [" & s & "] " & ec.GetGuid(i) & " f=" & ec.GetFlags(i) & " " & E() & " a=" & AddrHex(ec.GetAddress(i))
        If InStr(s, "TCP/IP") > 0 Then tcp = i
    Next
    L "conn 0 " & ec.GetName(0) & " " & E()
    L "conn n+1 " & ec.GetName(n + 1) & " " & E()
    Set ec = dp.GetDPEnumConnections("", DPCONNECTION_DIRECTPLAYLOBBY)
    L "lobby connections " & E() & " " & ec.GetCount
    Set ec = dp.GetDPEnumConnections(APPG, 0)
    L "connections of app " & E() & " " & ec.GetCount

    Set lob = dx.DirectPlayLobbyCreate
    L "lobby " & E() & " " & TypeName(lob)
    L "inet local " & AddrHex(lob.CreateINetAddress("127.0.0.1", 0)) & " " & E()
    L "inet empty " & AddrHex(lob.CreateINetAddress("", 0)) & " " & E()
    L "inet port " & AddrHex(lob.CreateINetAddress("192.168.56.1", 2300)) & " " & E()
    L "sp address " & AddrHex(lob.CreateServiceProviderAddress("{36E95EE0-8577-11CF-960C-0080C7534E82}")) & " " & E()
    L "ipx " & AddrHex(lob.CreateIPXAddress()) & " " & E()
    L "com " & AddrHex(lob.CreateComPortAddress(1, 57600, 0, 0, 0)) & " " & E()
    L "modems " & lob.GetModemCount & " " & E()
    Set la = lob.GetDPEnumLocalApplications
    L "local apps " & E() & " " & la.GetCount
    Set sd = dp.CreateSessionData
    L "sd new " & E() & " " & SdText(sd)
    sd.SetGuidInstance "{11111111-2222-3333-4444-555555555555}"
    sd.SetGuidApplication APPG
    sd.SetMaxPlayers 4
    sd.SetCurrentPlayers 2
    sd.SetSessionName "LB35 " & ChrW(&H3A9)
    sd.SetSessionPassword "pw"
    sd.SetUser1 1: sd.SetUser2 -2: sd.SetUser3 3: sd.SetUser4 &H7FFFFFFF
    sd.SetFlags DPSESSION_KEEPALIVE
    L "sd set " & E() & " " & sd.GetGuidInstance & " " & SdText(sd)
    sd.SetGuidApplication "not a guid"
    L "sd bad guid " & E() & " " & sd.GetGuidApplication

    Set m = dp.CreateMessage
    L "msg new " & E() & " " & TypeName(m) & " " & m.GetMessageSize
    m.WriteLong 7: L "wl " & m.GetMessageSize & " " & E()
    m.WriteShort -2: L "ws " & m.GetMessageSize & " " & E()
    m.WriteByte 200: L "wb " & m.GetMessageSize & " " & E()
    m.WriteSingle 1.5: L "wf " & m.GetMessageSize & " " & E()
    m.WriteDouble -2.25: L "wd " & m.GetMessageSize & " " & E()
    m.WriteString "Hi" & ChrW(&H3A9): L "wstr " & m.GetMessageSize & " " & E()
    m.WriteString "": L "wstr0 " & m.GetMessageSize & " " & E()
    m.WriteGuid APPG: L "wg " & m.GetMessageSize & " " & E()
    n = m.GetMessageSize
    Dim b() As Byte
    ReDim b(n - 1)
    m.GetMessageData b(0)
    L "data " & E() & " " & HexB(b, n)
    m.MoveToTop
    v = m.ReadLong: L "rl " & v & " " & E()
    sh = m.ReadShort: L "rs " & sh & " " & E()
    by = m.ReadByte: L "rb " & by & " " & E()
    sg = m.ReadSingle: L "rf " & sg & " " & E()
    db = m.ReadDouble: L "rd " & db & " " & E()
    s = m.ReadString: L "rstr [" & s & "] " & Len(s) & " " & E()
    s = m.ReadString: L "rstr0 [" & s & "] " & Len(s) & " " & E()
    s = m.ReadGuid: L "rg " & s & " " & E()
    v = 99: v = m.ReadLong: L "rl past " & v & " " & E()
    s = "x": s = m.ReadString: L "rstr past [" & s & "] " & E()
    m.MoveToTop
    s = m.ReadString: L "rstr at long [" & Len(s) & "] " & E()
    m.Clear: L "clear " & m.GetMessageSize & " " & E()
    b(0) = 1: b(1) = 2: b(2) = 3
    m.SetMessageData b(0), 3: L "setdata " & m.GetMessageSize & " " & E() & " " & MsgDump(m)
    v = m.ReadLong: L "rl short " & v & " " & E()

    ' ---- the errors before InitializeConnection
    dp.GetCaps caps, 0: L "caps0 " & E()
    v = dp.CreatePlayer("a", "b", 0, 0): L "player0 " & E()
    dp.Open sd, DPOPEN_CREATE: L "open0 " & E()
    Set es = dp.GetDPEnumSessions(sd, 100, 0): L "enumsess0 " & E()
    dp.Close: L "close0 " & E()
    Set m = dp.CreateMessage
    dp.Send 1, 0, 0, m: L "send0 " & E()
    v = dp.GetMessageCount(1): L "count0 " & v & " " & E()
    Set m = dp.Receive(v, n, DPRECEIVE_ALL): L "receive0 " & E()

    ' ---- B: a session of TCP/IP on this computer
    Set ec = dp.GetDPEnumConnections("", 0)
    dp.InitializeConnection ec.GetAddress(tcp): L "init " & E()
    dp.InitializeConnection ec.GetAddress(tcp): L "init again " & E()
    dp.GetCaps caps, 0: L "caps init " & E()
    Set sd = dp.CreateSessionData
    sd.SetGuidApplication APPG
    sd.SetMaxPlayers 4
    sd.SetSessionName "LB35 session"
    sd.SetUser1 35
    dp.Open sd, DPOPEN_CREATE: L "host open " & E()
    Set sq = Desc(dp)
    INSTG = sq.GetGuidInstance
    L "host desc " & E() & " " & SdText(sq) & " len=" & Len(INSTG)
    dp.GetCaps caps, 0: L "host caps " & E() & " " & CapsText(caps)
    dp.GetCaps caps, DPGETCAPS_GUARANTEED: L "host caps g " & E() & " " & CapsText(caps)
    HP = dp.CreatePlayer("Host", "Host Player", 0, 0)
    L "host player " & E() & " " & IIf(HP <> 0, "id", "0") & " fn=" & dp.GetPlayerFriendlyName(HP) & " ln=" & dp.GetPlayerFormalName(HP) & " fl=" & dp.GetPlayerFlags(HP) & " " & E()
    dp.GetPlayerCaps HP, caps, 0: L "host player caps " & E() & " " & CapsText(caps)
    Drain dp, "H", 300
    Players dp, "host players", 0

    Set dp2 = dx.DirectPlayCreate("")
    dp2.InitializeConnection lob.CreateINetAddress("127.0.0.1", 0): L "client init " & E()
    Set sq = dp2.CreateSessionData
    sq.SetGuidApplication APPG
    Set es = dp2.GetDPEnumSessions(sq, 1500, DPENUMSESSIONS_AVAILABLE)
    L "enum sessions " & E() & " n=" & es.GetCount
    For i = 1 To es.GetCount
        L "session " & i & " " & SdText(es.GetItem(i))
    Next
    Set sq = es.GetItem(1)
    dp2.Open sq, DPOPEN_JOIN: L "client open " & E()
    L "client desc " & SdText(Desc(dp2))
    dp2.GetCaps caps, 0: L "client caps " & E() & " " & CapsText(caps)
    Players dp2, "client sees", 0
    Drain dp2, "C0", 500
    CP = dp2.CreatePlayer("Client", "Client Player", 0, 0)
    L "client player " & E() & " fl=" & dp2.GetPlayerFlags(CP) & " host's fl=" & dp2.GetPlayerFlags(HP) & " " & E()
    Drain dp, "H", 800
    Drain dp2, "C", 300
    Players dp, "host players", 0
    Players dp2, "client players", 0
    L "host's view of C fn=" & dp.GetPlayerFriendlyName(CP) & " fl=" & dp.GetPlayerFlags(CP) & " " & E()
    L "host desc " & SdText(Desc(dp))

    dp.Send HP, CP, 0, NewMsg(dp, "to client", 1): L "send h>c " & E()
    Drain dp2, "C", 800
    dp2.Send CP, HP, DPSEND_GUARANTEED, NewMsg(dp2, "to host g", 2): L "send c>h g " & E()
    Drain dp, "H", 800
    dp.Send HP, DPID_ALLPLAYERS, 0, NewMsg(dp, "to all", 3): L "send h>all " & E()
    Drain dp, "H", 500
    Drain dp2, "C", 500
    dp2.SendChatMessage CP, HP, 0, "chat " & ChrW(&H3A9): L "chat c>h " & E()
    Drain dp, "H", 800
    v = dp.GetMessageCount(HP): L "count h " & v & " " & E()
    dp.Send HP, CP, 0, NewMsg(dp, "peek", 4)
    Sleep 500: DoEvents
    v = dp2.GetMessageCount(CP): L "count c " & v & " " & E()
    Set m = dp2.Receive(i, n, DPRECEIVE_PEEK Or DPRECEIVE_ALL): L "peek " & E() & " " & MsgDump(m)
    Drain dp2, "C", 300

    GP = dp.CreateGroup("Grp", "Group Long", 0): L "group " & E() & " " & dp.GetGroupShortName(GP) & "/" & dp.GetGroupLongName(GP) & " fl=" & dp.GetGroupFlags(GP) & " " & E()
    Drain dp2, "C", 800
    Groups dp2, "client groups"
    dp.AddPlayerToGroup GP, CP: L "add c to g " & E()
    dp.AddPlayerToGroup GP, HP: L "add h to g " & E()
    Drain dp, "H", 800
    Drain dp2, "C", 300
    Players dp2, "client group players", GP
    dp.Send HP, GP, 0, NewMsg(dp, "to group", 5): L "send h>g " & E()
    Drain dp, "H", 500
    Drain dp2, "C", 300
    GP2 = dp2.CreateGroupInGroup(GP, "Sub", "Sub Group", 0): L "group in group " & E() & " parent=" & Nm(dp2.GetGroupParent(GP2)) & " " & E()
    Drain dp, "H", 800
    dp.DeletePlayerFromGroup GP, CP: L "del c from g " & E()
    Drain dp2, "C", 800
    dp.DestroyGroup GP: L "destroy g " & E()
    Drain dp, "H", 500
    Drain dp2, "C", 500

    dp2.SetPlayerData CP, "data of C", DPSET_GUARANTEED: L "c data " & E()
    Drain dp, "H", 800
    L "host reads c data [" & dp.GetPlayerData(CP, DPGET_REMOTE) & "] " & E()
    dp2.SetPlayerName CP, "Client2", "Client Player 2", DPSET_GUARANTEED: L "c name " & E()
    Drain dp, "H", 800
    L "host reads c name " & dp.GetPlayerFriendlyName(CP) & "/" & dp.GetPlayerFormalName(CP) & " " & E()
    Set sq = Desc(dp)
    sq.SetSessionName "LB35 renamed"
    sq.SetUser2 7
    dp.SetSessionDesc sq: L "set desc " & E()
    Drain dp2, "C", 800
    L "client desc " & SdText(Desc(dp2))

    dp2.DestroyPlayer CP: L "destroy c " & E()
    Drain dp, "H", 800
    L "host desc " & SdText(Desc(dp))
    dp2.Close: L "client close " & E()
    Drain dp, "H", 500
    Players dp, "host players", 0
    dp.DestroyPlayer HP: L "destroy h " & E()
    dp.Close: L "host close " & E()
    dp.Close: L "close again " & E()
    v = dp.CreatePlayer("a", "b", 0, 0): L "player after close " & E()
    L "end"
End Sub
