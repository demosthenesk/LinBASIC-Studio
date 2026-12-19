Attribute VB_Name = "M"
' Phase 55 r_dpmdm (VB6 oracle VB-TESTS/DEV-55 r_dpmdm, Windows XP): DirectPlay 4 of DirectX 7 over modems - a host that
' answers on the next to last modem of the computer, a client that dials on the last one (the modems joined by a
' telephone line: a modem emulator), in one program: the caps, players, messages, chat, data, Close; a client without
' a number (its dialog cancelled)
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
    Dim dp As DirectPlay4, dp2 As DirectPlay4, dp3 As DirectPlay4, lob As DirectPlayLobby3
    Dim i As Long, n As Long, s As String, sd As DirectPlaySessionData, m1 As String, m2 As String
    Dim m As DirectPlayMessage, caps As DPCAPS, es As DirectPlayEnumSessions, sq As DirectPlaySessionData, v As Long
    Set lob = dx.DirectPlayLobbyCreate
    n = lob.GetModemCount
    L "modems " & E() & IIf(n >= 2, " two or more", " " & n)
    m1 = lob.GetModemName(n - 1): m2 = lob.GetModemName(n)
    If Environ$("LB55_LIST") <> "" Then
        For i = 1 To n
            L "modem " & i & " [" & lob.GetModemName(i) & "] " & E()
        Next
    End If
    Set dp = dx.DirectPlayCreate("")
    dp.InitializeConnection lob.CreateModemAddress(m1, ""): L "init " & E()
    dp.GetCaps caps, 0: L "caps init " & E() & " " & CapsText(caps)
    Set sd = dp.CreateSessionData
    sd.SetGuidApplication APPG
    sd.SetMaxPlayers 4
    sd.SetSessionName "LB55 modem"
    sd.SetUser1 55
    dp.Open sd, DPOPEN_CREATE: L "host open " & E()
    Set sq = Desc(dp)
    INSTG = sq.GetGuidInstance
    L "host desc " & E() & " " & SdText(sq)
    dp.GetCaps caps, 0: L "host caps " & E() & " " & CapsText(caps)
    HP = dp.CreatePlayer("Host", "Host Player", 0, 0)
    L "host player " & E() & " fl=" & dp.GetPlayerFlags(HP) & " " & E()
    L "host player address " & AddrHex(dp.GetPlayerAddress(HP)) & " " & E()
    Set dp2 = dx.DirectPlayCreate("")
    dp2.InitializeConnection lob.CreateModemAddress(m2, "5551234"): L "client init " & E()
    dp2.GetCaps caps, 0: L "client caps init " & E() & " " & CapsText(caps)
    Set sq = dp2.CreateSessionData
    sq.SetGuidApplication APPG
    Set es = dp2.GetDPEnumSessions(sq, 5000, DPENUMSESSIONS_AVAILABLE)
    L "enum sessions " & E() & " n=" & es.GetCount
    For i = 1 To es.GetCount
        L "session " & i & " " & SdText(es.GetItem(i))
    Next
    Set sq = es.GetItem(1)
    dp2.Open sq, DPOPEN_JOIN: L "client open " & E()
    L "client desc " & SdText(Desc(dp2))
    dp2.GetCaps caps, 0: L "client caps " & E() & " " & CapsText(caps)
    Drain dp2, "C0", 500
    CP = dp2.CreatePlayer("Client", "Client Player", 0, 0)
    L "client player " & E() & " fl=" & dp2.GetPlayerFlags(CP) & " " & E()
    Drain dp, "H", 1500
    Players dp, "host players", 0
    Players dp2, "client players", 0
    dp.GetPlayerCaps CP, caps, 0: L "host: caps of C " & E() & " " & CapsText(caps)
    L "client: address of H " & AddrHex(dp2.GetPlayerAddress(HP)) & " " & E()
    dp.Send HP, CP, 0, NewMsg(dp, "to client", 1): L "send h>c " & E()
    Drain dp2, "C", 1500
    dp2.Send CP, HP, DPSEND_GUARANTEED, NewMsg(dp2, "to host g", 2): L "send c>h g " & E()
    Drain dp, "H", 1500
    dp2.SendChatMessage CP, HP, 0, "chat " & ChrW(&H3A9): L "chat c>h " & E()
    Drain dp, "H", 1500
    dp2.SetPlayerData CP, "data of C", DPSET_GUARANTEED: L "c data " & E()
    Drain dp, "H", 1500
    dp2.DestroyPlayer CP: L "destroy c " & E()
    Drain dp, "H", 1500
    dp2.Close: L "client close " & E()
    Drain dp, "H", 3000
    Players dp, "host players", 0
    dp.DestroyPlayer HP: L "destroy h " & E()
    dp.Close: L "host close " & E()
    Set dp2 = Nothing
    Set dp = Nothing
    ' ---- a client without a number: the dialog of the modem provider (cancelled)
    Set dp3 = dx.DirectPlayCreate("")
    dp3.InitializeConnection lob.CreateModemAddress(m2, ""): L "init no number " & E()
    Set sq = dp3.CreateSessionData
    sq.SetGuidApplication APPG
    Set es = dp3.GetDPEnumSessions(sq, 500, DPENUMSESSIONS_AVAILABLE): L "enum no number " & E()
    dp3.Close: L "close no number " & E()
    L "end"
End Sub
