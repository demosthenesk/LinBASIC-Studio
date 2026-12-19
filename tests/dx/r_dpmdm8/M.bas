Attribute VB_Name = "M"
' Phase 55 r_dpmdm8 (VB6 oracle VB-TESTS/DEV-55 r_dpmdm8, Windows XP): DirectPlay 8 of DirectX 8 over modems - the service
' providers, the caps of the modem provider; a session of two peers in one program: A hosts on a modem and answers, B
' dials 5551234 on another (the modems joined by a telephone line: a modem emulator); SendTo, a group, player info, Close.
' The devices of dpnet's modem provider: its GUID with the number of the modem in its first byte (1, 2: the modems of
' the computer, as Windows lists them), or the command line "{guid A} {guid B}"
Public dx As New DirectX8, fo As Integer
Public Names As New Collection, Found As Boolean, HostUrl As String, DevUrl As String
Public Const AppGuid = "{5E5D7B2C-1A2B-4C3D-9E8F-0123456789A5}"
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Sub Lg(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function PName(ByVal id As Long) As String
    On Error Resume Next
    If id = 0 Then PName = "all": Exit Function
    PName = Names("k" & id)
    If Err.Number Then PName = "?"
End Function
Sub Wait(ms As Long)
    Dim t As Single
    t = Timer
    Do While (Timer - t) * 1000 < ms
        DoEvents
        Sleep 10
    Loop
End Sub
Function SerAddr(dev As String) As DirectPlay8Address
    Set SerAddr = dx.DirectPlayAddressCreate
    SerAddr.SetSP DP8SP_MODEM
    If dev <> "" Then SerAddr.SetDevice dev
End Function
Function AddrText(a As DirectPlay8Address) As String
    Dim s As String, n As Long, v As String, l As Long
    On Error Resume Next
    n = -1: n = a.GetNumComponents: s = "n=" & n & " " & E()
    v = "-": v = a.GetSP: s = s & " sp=" & v & " " & E()
    v = "-": v = a.GetDevice: s = s & " dev=" & v & " " & E()
    l = -1: l = a.GetComponentLong(DPN_KEY_BAUD): s = s & " baud=" & l & " " & E()
    v = "-": v = a.GetComponentString(DPN_KEY_BAUD): s = s & " baud$=" & v & " " & E()
    v = "-": v = a.GetComponentString(DPN_KEY_STOPBITS): s = s & " stop=" & v & " " & E()
    v = "-": v = a.GetComponentString(DPN_KEY_PARITY): s = s & " parity=" & v & " " & E()
    v = "-": v = a.GetComponentString(DPN_KEY_FLOWCONTROL): s = s & " flow=" & v & " " & E()
    v = "-": v = a.GetComponentString(DPN_KEY_PHONENUMBER): s = s & " phone=" & v & " " & E()
    v = "-": v = a.GetURL: s = s & " url=" & v & " " & E()
    AddrText = s
End Function
Sub Players(tag As String, p As DirectPlay8Peer)
    Dim n As Long, k As Long, id As Long, pi As DPN_PLAYER_INFO, s As String
    On Error Resume Next
    n = p.GetCountPlayersAndGroups(DPNENUM_PLAYERS)
    s = tag & " players " & n & " " & E() & ":"
    For k = 1 To n
        id = p.GetPlayerOrGroup(k)
        pi = p.GetPeerInfo(id, 0)
        s = s & " " & pi.Name & "/" & pi.lPlayerFlags
    Next
    n = p.GetCountPlayersAndGroups(DPNENUM_GROUPS)
    s = s & " groups " & n
    Lg s & " " & E()
End Sub
Function FindId(p As DirectPlay8Peer, nm As String) As Long
    Dim n As Long, k As Long, id As Long, pi As DPN_PLAYER_INFO
    n = p.GetCountPlayersAndGroups(DPNENUM_PLAYERS)
    For k = 1 To n
        id = p.GetPlayerOrGroup(k)
        pi = p.GetPeerInfo(id, 0)
        If pi.Name = nm Then FindId = id
    Next
End Function
Function Msg(n As Long, s As String) As Byte()
    Dim b() As Byte, o As Long
    o = NewBuffer(b)
    AddDataToBuffer b, n, 4, o
    AddStringToBuffer b, s, o
    ReDim Preserve b(o - 1)
    Msg = b
End Function
Sub SetName(ByVal id As Long, nm As String)
    On Error Resume Next
    Names.Remove "k" & id
    Names.Add nm, "k" & id
End Sub
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim A As DirectPlay8Peer, B As DirectPlay8Peer, SA As FA, SB As FB
    Dim n As Long, k As Long, sp As DPN_SERVICE_PROVIDER_INFO, h As Long, devA As String, devB As String, w() As String
    w = Split(Trim$(Command$), " ")
    devA = "{735D5A42-8249-4628-BE0C-F4DC6836ACDD}": devB = "{735D5A41-8249-4628-BE0C-F4DC6836ACDD}"
    If UBound(w) >= 1 Then devA = w(0): devB = w(1)
    Set SA = FA: Set SB = FB
    Set A = dx.DirectPlayPeerCreate: Set B = dx.DirectPlayPeerCreate
    SA.Tg = "A": Set SA.P = A
    SB.Tg = "B": Set SB.P = B
    A.RegisterMessageHandler SA
    B.RegisterMessageHandler SB
    n = A.GetCountServiceProviders
    Lg "nsp " & n & " " & E()
    For k = 1 To n
        sp = A.GetServiceProvider(k)
        Lg "sp" & k & " " & sp.Name & " " & sp.Guid & " " & sp.lFlags & " " & E()
    Next
    Dim spcp As DPN_SP_CAPS
    spcp = A.GetSPCaps(DP8SP_SERIAL, 0)
    Lg "spcaps serial " & E() & " " & spcp.lSize & " " & spcp.lFlags & " " & spcp.lNumThreads & " " & spcp.lDefaultEnumCount & " " & spcp.lDefaultEnumRetryInterval & " " & spcp.lDefaultEnumTimeout & " " & spcp.lMaxEnumPayloadSize & " " & spcp.lBuffersPerThread & " " & spcp.lSystemBufferSize
    spcp = A.GetSPCaps(DP8SP_MODEM, 0)
    Lg "spcaps modem " & E() & " " & spcp.lSize & " " & spcp.lFlags & " " & spcp.lNumThreads & " " & spcp.lDefaultEnumCount & " " & spcp.lDefaultEnumRetryInterval & " " & spcp.lDefaultEnumTimeout & " " & spcp.lMaxEnumPayloadSize & " " & spcp.lBuffersPerThread & " " & spcp.lSystemBufferSize
    Dim ad As DPN_APPLICATION_DESC, pi As DPN_PLAYER_INFO
    ad.guidApplication = AppGuid: ad.SessionName = "Mdm55": ad.lMaxPlayers = 4
    ' A hosts
    pi.Name = "Alice": pi.lInfoFlags = DPNINFO_NAME
    A.SetPeerInfo pi, DPNOP_SYNC
    If devA = "" Then A.Host ad, SerAddr(devA), DPNHOST_OKTOQUERYFORADDRESSING Else A.Host ad, SerAddr(devA), 0
    Lg "host " & E()
    Lg "A dev " & AddrText(SerAddr(devA))
    Wait 500
    ad = A.GetApplicationDesc(0)
    Lg "appdesc " & E() & " " & ad.SessionName & " " & ad.lCurrentPlayers & "/" & ad.lMaxPlayers & " " & ad.lFlags
    Dim la As DirectPlay8Address
    Set la = A.GetLocalHostAddress(0)
    Lg "local host " & E() & " " & AddrText(la)
    Players "A", A
    ' B enumerates
    Dim d2 As DPN_APPLICATION_DESC
    d2.guidApplication = AppGuid
    Dim hq As DirectPlay8Address
    Set hq = dx.DirectPlayAddressCreate
    hq.SetSP DP8SP_MODEM
    hq.AddComponentString DPN_KEY_PHONENUMBER, "5551234"
    h = B.EnumHosts(d2, hq, SerAddr(devB), 2, 500, 2000, IIf(devB = "", DPNENUMHOSTS_OKTOQUERYFORADDRESSING, 0), ByVal 0&, 0)
    Lg "enum " & (h <> 0) & " " & E()
    Wait 40000
    Lg "found " & Found
    pi.Name = "Bob"
    B.SetPeerInfo pi, DPNOP_SYNC
    Dim ha As DirectPlay8Address, da As DirectPlay8Address
    Set ha = dx.DirectPlayAddressCreate: ha.BuildFromURL HostUrl
    Set da = dx.DirectPlayAddressCreate: da.BuildFromURL DevUrl
    Lg "ha " & AddrText(ha)
    Lg "da " & AddrText(da)
    B.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connect " & E()
    Wait 3000
    Players "A", A
    Players "B", B
    ad = B.GetApplicationDesc(0)
    Lg "appdescB " & E() & " " & ad.SessionName & " " & ad.lCurrentPlayers & "/" & ad.lMaxPlayers
    Dim bob As Long, alice As Long, ci As DPN_CONNECTION_INFO
    bob = FindId(A, "Bob"): alice = FindId(B, "Alice")
    Lg "ids " & (bob <> 0) & " " & (alice <> 0)
    Set la = A.GetPeerAddress(bob, 0)
    Lg "A: address of Bob " & E() & " " & AddrText(la)
    Set la = B.GetPeerAddress(alice, 0)
    Lg "B: address of Alice " & E() & " " & AddrText(la)
    h = B.SendTo(DPNID_ALL_PLAYERS_GROUP, Msg(42, "hi all"), 0, 0)
    Lg "send1 " & (h <> 0) & " " & E()
    Wait 800
    h = A.SendTo(bob, Msg(7, "to bob"), 0, DPNSEND_NOLOOPBACK)
    Lg "send2 " & (h <> 0) & " " & E()
    Wait 800
    h = A.SendTo(bob, Msg(8, String(300, "z")), 0, DPNSEND_GUARANTEED Or DPNSEND_NOLOOPBACK)
    Lg "send3 " & (h <> 0) & " " & E()
    Wait 2500
    Dim gi As DPN_GROUP_INFO, gid As Long
    gi.Name = "Grp": gi.lInfoFlags = DPNINFO_NAME
    h = A.CreateGroup(gi, 0)
    Lg "group " & (h <> 0) & " " & E()
    Wait 800
    gid = A.GetPlayerOrGroup(A.GetCountPlayersAndGroups(DPNENUM_PLAYERS Or DPNENUM_GROUPS))
    h = A.AddPlayerToGroup(gid, bob, 0)
    Lg "addp " & (h <> 0) & " " & E()
    Wait 800
    h = A.SendTo(gid, Msg(10, "to grp"), 0, DPNSEND_NOLOOPBACK)
    Lg "send5 " & (h <> 0) & " " & E()
    Wait 800
    h = A.DestroyGroup(gid, 0)
    Lg "destg " & E()
    Wait 800
    pi.Name = "Bobby"
    B.SetPeerInfo pi, 0
    Lg "rename " & E()
    Wait 800
    pi = A.GetPeerInfo(bob, 0)
    Lg "renamed " & pi.Name & " " & E()
    B.Close 0
    Lg "closeB " & E()
    Wait 1500
    Players "A", A
    A.Close 0
    Lg "closeA " & E()
    Wait 500
    Lg "-----"
    Print #fo, SA.Log;
    Lg "-----"
    Print #fo, SB.Log;
    A.UnRegisterMessageHandler: B.UnRegisterMessageHandler
    Lg "end"
    Close #fo
    Set SA = Nothing: Set SB = Nothing
    Unload FA: Unload FB
    End
End Sub
