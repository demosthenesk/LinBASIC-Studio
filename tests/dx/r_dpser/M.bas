Attribute VB_Name = "M"
' Phase 55 r_dpser (VB6 oracle VB-TESTS/DEV-55 r_dpser, Windows 7): DirectPlay 4 of DirectX 7 over the serial link - the connections, the addresses of the serial
' link and the modem, the modems; a host on COM p1 and a client on COM p2 in one program (the two ports joined by a null
' modem): players, groups, messages, chat, data, names, the session's description; a port that is not there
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
    Dim dp As DirectPlay4, dp2 As DirectPlay4, dp3 As DirectPlay4, lob As DirectPlayLobby3, ec As DirectPlayEnumConnections
    Dim i As Long, n As Long, s As String, a As DirectPlayAddress, sd As DirectPlaySessionData
    Dim m As DirectPlayMessage, caps As DPCAPS, es As DirectPlayEnumSessions, sq As DirectPlaySessionData, v As Long
    Dim p1 As Long, p2 As Long, baud As Long, w() As String
    p1 = 1: p2 = 2: baud = 57600
    w = Split(Trim$(Command$), " ")
    If UBound(w) >= 2 Then p1 = Val(w(0)): p2 = Val(w(1)): baud = Val(w(2))

    ' ---- A: the connections and the addresses of the serial link and the modem
    Set dp = dx.DirectPlayCreate("")
    Set ec = dp.GetDPEnumConnections("", 0)
    n = ec.GetCount
    L "connections " & E() & " " & n
    For i = 1 To n
        L "conn " & i & " " & ec.GetGuid(i) & " f=" & ec.GetFlags(i) & " " & E() & " a=" & AddrHex(ec.GetAddress(i))
    Next
    Set lob = dx.DirectPlayLobbyCreate
    L "com1 " & AddrHex(lob.CreateComPortAddress(1, 57600, 0, 0, 0)) & " " & E()
    L "com2 " & AddrHex(lob.CreateComPortAddress(2, 115200, 2, 2, 4)) & " " & E()
    L "com odd " & AddrHex(lob.CreateComPortAddress(0, 0, 9, 9, 9)) & " " & E()
    L "modem phone " & AddrHex(lob.CreateModemAddress("", "5551234")) & " " & E()
    L "modem name " & AddrHex(lob.CreateModemAddress("Some Modem", "")) & " " & E()
    L "modem both " & AddrHex(lob.CreateModemAddress("M", "1")) & " " & E()
    L "modem none " & AddrHex(lob.CreateModemAddress("", "")) & " " & E()
    n = lob.GetModemCount
    L "modems " & E()
    s = "": s = lob.GetModemName(0): L "modem 0 [" & s & "] " & E()
    s = "": s = lob.GetModemName(n + 1): L "modem n+1 [" & s & "] " & E()

    ' ---- B: a session over the serial link: the host on COM p1, the client on COM p2 (two objects of this program)
    dp.InitializeConnection lob.CreateComPortAddress(p1, baud, 0, 0, 0): L "init " & E()
    dp.InitializeConnection lob.CreateComPortAddress(p1, baud, 0, 0, 0): L "init again " & E()
    dp.GetCaps caps, 0: L "caps init " & E() & " " & CapsText(caps)
    Set sd = dp.CreateSessionData
    sd.SetGuidApplication APPG
    sd.SetMaxPlayers 4
    sd.SetSessionName "LB55 serial"
    sd.SetUser1 55
    dp.Open sd, DPOPEN_CREATE: L "host open " & E()
    Set sq = Desc(dp)
    INSTG = sq.GetGuidInstance
    L "host desc " & E() & " " & SdText(sq) & " len=" & Len(INSTG)
    dp.GetCaps caps, 0: L "host caps " & E() & " " & CapsText(caps)
    dp.GetCaps caps, DPGETCAPS_GUARANTEED: L "host caps g " & E() & " " & CapsText(caps)
    HP = dp.CreatePlayer("Host", "Host Player", 0, 0)
    L "host player " & E() & " " & IIf(HP <> 0, "id", "0") & " fn=" & dp.GetPlayerFriendlyName(HP) & " fl=" & dp.GetPlayerFlags(HP) & " " & E()
    dp.GetPlayerCaps HP, caps, 0: L "host player caps " & E() & " " & CapsText(caps)
    L "host player address " & AddrHex(dp.GetPlayerAddress(HP)) & " " & E()
    Drain dp, "H", 300

    Set dp2 = dx.DirectPlayCreate("")
    dp2.InitializeConnection lob.CreateComPortAddress(p2, baud, 0, 0, 0): L "client init " & E()
    dp2.GetCaps caps, 0: L "client caps init " & E() & " " & CapsText(caps)
    Set sq = dp2.CreateSessionData
    sq.SetGuidApplication APPG
    Set es = dp2.GetDPEnumSessions(sq, 3000, DPENUMSESSIONS_AVAILABLE)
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
    dp.GetPlayerCaps CP, caps, 0: L "host: caps of C " & E() & " " & CapsText(caps)
    dp2.GetPlayerCaps HP, caps, 0: L "client: caps of H " & E() & " " & CapsText(caps)
    L "host: address of C " & AddrHex(dp.GetPlayerAddress(CP)) & " " & E()
    L "client: address of H " & AddrHex(dp2.GetPlayerAddress(HP)) & " " & E()

    dp.Send HP, CP, 0, NewMsg(dp, "to client", 1): L "send h>c " & E()
    Drain dp2, "C", 800
    dp2.Send CP, HP, DPSEND_GUARANTEED, NewMsg(dp2, "to host g", 2): L "send c>h g " & E()
    Drain dp, "H", 800
    dp.Send HP, DPID_ALLPLAYERS, 0, NewMsg(dp, "to all", 3): L "send h>all " & E()
    Drain dp, "H", 500
    Drain dp2, "C", 500
    dp2.SendChatMessage CP, HP, 0, "chat " & ChrW(&H3A9): L "chat c>h " & E()
    Drain dp, "H", 800
    Set m = dp.CreateMessage
    m.WriteString String(3000, "x")
    m.WriteLong 77
    dp.Send HP, CP, DPSEND_GUARANTEED, m: L "send big " & E()
    Drain dp2, "C", 1500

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
    sq.SetSessionName "LB55 renamed"
    sq.SetUser2 7
    dp.SetSessionDesc sq: L "set desc " & E()
    Drain dp2, "C", 800
    L "client desc " & SdText(Desc(dp2))

    dp2.DestroyPlayer CP: L "destroy c " & E()
    Drain dp, "H", 800
    L "host desc " & SdText(Desc(dp))
    dp2.Close: L "client close " & E()
    Drain dp, "H", 1500
    Players dp, "host players", 0
    dp.DestroyPlayer HP: L "destroy h " & E()
    dp.Close: L "host close " & E()
    Set dp2 = Nothing
    Set dp = Nothing

    ' ---- C: a port that is not there
    Set dp3 = dx.DirectPlayCreate("")
    dp3.InitializeConnection lob.CreateComPortAddress(9, baud, 0, 0, 0): L "init com9 " & E()
    Set sd = dp3.CreateSessionData
    sd.SetGuidApplication APPG
    sd.SetSessionName "LB55 nine"
    dp3.Open sd, DPOPEN_CREATE: L "open com9 " & E()
    Set sq = dp3.CreateSessionData
    sq.SetGuidApplication APPG
    Set es = dp3.GetDPEnumSessions(sq, 500, DPENUMSESSIONS_AVAILABLE): L "enum com9 " & E()
    dp3.Close: L "close com9 " & E()
    L "end"
End Sub
