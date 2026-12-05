Attribute VB_Name = "M"
' Phase 20.4 rd42: DirectPlay 8 of DirectX 8 - a session of two peers in one program over TCP/IP (127.0.0.1): Host,
' EnumHosts, Connect, SendTo (all, one, a group), groups, player info, Close; a connection the host rejects
Public dx As New DirectX8, fo As Integer
Public Names As New Collection, Found As Boolean, HostUrl As String, DevUrl As String
Public Const AppGuid = "{5E5D7B2C-1A2B-4C3D-9E8F-0123456789AB}"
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
Function Addr(host As String, port As Long) As DirectPlay8Address
    Set Addr = dx.DirectPlayAddressCreate
    Addr.SetSP DP8SP_TCPIP
    If host <> "" Then Addr.AddComponentString DPN_KEY_HOSTNAME, host
    If port <> 0 Then Addr.AddComponentLong DPN_KEY_PORT, port
End Function
Sub Players(tag As String, p As DirectPlay8Peer)
    Dim n As Long, k As Long, id As Long, pi As DPN_PLAYER_INFO, s As String
    On Error Resume Next
    n = p.GetCountPlayersAndGroups(DPNENUM_PLAYERS)
    s = tag & " players " & n & " " & E() & ":"
    For k = 1 To n
        id = p.GetPlayerOrGroup(k)
        pi = p.GetPeerInfo(id, 0)
        s = s & " " & pi.Name & "/" & pi.lPlayerFlags & "/" & (id = 0)
    Next
    n = p.GetCountPlayersAndGroups(DPNENUM_GROUPS)
    s = s & " groups " & n & " all " & p.GetCountPlayersAndGroups(DPNENUM_PLAYERS Or DPNENUM_GROUPS)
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
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim A As DirectPlay8Peer, B As DirectPlay8Peer, C As DirectPlay8Peer
    Dim SA As FA, SB As FB, SC As FC
    Set SA = FA: Set SB = FB: Set SC = FC
    Dim n As Long, k As Long, sp As DPN_SERVICE_PROVIDER_INFO, h As Long
    Set A = dx.DirectPlayPeerCreate: Set B = dx.DirectPlayPeerCreate: Set C = dx.DirectPlayPeerCreate
    SA.Tg = "A": Set SA.P = A
    SB.Tg = "B": Set SB.P = B
    SC.Tg = "C": Set SC.P = C
    A.RegisterMessageHandler SA
    Lg "reg " & E()
    B.RegisterMessageHandler SB
    C.RegisterMessageHandler SC
    A.RegisterMessageHandler SA
    Lg "reg2 " & E()
    n = A.GetCountServiceProviders
    Lg "nsp " & n & " " & E()
    For k = 1 To n
        sp = A.GetServiceProvider(k)
        Lg "sp" & k & " " & sp.Name & " " & sp.Guid & " " & sp.lFlags & " " & E()
    Next
    sp = A.GetServiceProvider(n + 1)
    Lg "spbad " & E()
    Dim c1 As DPN_CAPS
    c1 = A.GetCaps(0)
    Lg "caps " & E() & " " & c1.lSize & " " & c1.lFlags & " " & c1.lConnectTimeout & " " & c1.lConnectRetries & " " & c1.lTimeoutUntilKeepAlive
    Dim spcp As DPN_SP_CAPS
    spcp = A.GetSPCaps(DP8SP_TCPIP, 0)
    Lg "spcaps " & E() & " " & spcp.lSize & " " & spcp.lFlags & " " & spcp.lNumThreads & " " & spcp.lDefaultEnumCount & " " & spcp.lDefaultEnumRetryInterval & " " & spcp.lDefaultEnumTimeout & " " & spcp.lMaxEnumPayloadSize & " " & spcp.lBuffersPerThread & " " & spcp.lSystemBufferSize
    Dim ad As DPN_APPLICATION_DESC
    ad = A.GetApplicationDesc(0)
    Lg "appdesc0 " & E()
    Lg "count0 " & A.GetCountPlayersAndGroups(DPNENUM_PLAYERS) & " " & E()
    Dim pi As DPN_PLAYER_INFO
    pi.Name = "Alice": pi.lInfoFlags = DPNINFO_NAME
    A.SetPeerInfo pi, DPNOP_SYNC
    Lg "setinfo " & E()
    ad.guidApplication = AppGuid: ad.SessionName = "Sess": ad.lMaxPlayers = 3
    A.Host ad, Addr("", 2399), 0
    Lg "host " & E()
    Wait 500
    ad = A.GetApplicationDesc(0)
    Lg "appdesc " & E() & " " & ad.lSize & " " & ad.SessionName & " " & ad.lCurrentPlayers & "/" & ad.lMaxPlayers & " " & ad.lFlags & " " & ad.guidApplication & " " & Len(ad.guidInstance)
    Players "A", A
    A.Host ad, Addr("", 2398), 0
    Lg "host2 " & E()
    ' enumeration
    Dim d2 As DPN_APPLICATION_DESC
    d2.guidApplication = AppGuid
    h = B.EnumHosts(d2, Addr("127.0.0.1", 0), Addr("", 0), 2, 300, 1500, 0, ByVal 0&, 0)
    Lg "enum " & (h <> 0) & " " & E()
    Wait 2500
    Lg "found " & Found
    ' connection
    pi.Name = "Bob"
    B.SetPeerInfo pi, DPNOP_SYNC
    Dim ha As DirectPlay8Address, da As DirectPlay8Address
    Set ha = dx.DirectPlayAddressCreate: ha.BuildFromURL HostUrl
    Set da = dx.DirectPlayAddressCreate: da.BuildFromURL DevUrl
    B.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connect " & E()
    Wait 1500
    Players "A", A
    Players "B", B
    ad = B.GetApplicationDesc(0)
    Lg "appdescB " & E() & " " & ad.SessionName & " " & ad.lCurrentPlayers & "/" & ad.lMaxPlayers
    ' sends
    Dim bob As Long, alice As Long
    bob = FindId(A, "Bob"): alice = FindId(B, "Alice")
    Lg "ids " & (bob <> 0) & " " & (alice <> 0) & " " & (bob = FindId(B, "Bob")) & " " & (alice = FindId(A, "Alice"))
    h = B.SendTo(DPNID_ALL_PLAYERS_GROUP, Msg(42, "hi all"), 0, 0)
    Lg "send1 " & (h <> 0) & " " & E()
    Wait 500
    h = A.SendTo(bob, Msg(7, "to bob"), 0, DPNSEND_NOLOOPBACK)
    Lg "send2 " & (h <> 0) & " " & E()
    Wait 500
    h = A.SendTo(DPNID_ALL_PLAYERS_GROUP, Msg(8, "sync"), 0, DPNSEND_SYNC Or DPNSEND_NOLOOPBACK)
    Lg "send3 " & h & " " & E()
    Wait 500
    h = A.SendTo(12345, Msg(9, "nobody"), 0, 0)
    Lg "send4 " & E()
    Wait 300
    ' a group
    Dim gi As DPN_GROUP_INFO, gid As Long
    gi.Name = "Grp": gi.lInfoFlags = DPNINFO_NAME
    h = A.CreateGroup(gi, 0)
    Lg "group " & (h <> 0) & " " & E()
    Wait 500
    Players "A", A
    gid = A.GetPlayerOrGroup(A.GetCountPlayersAndGroups(DPNENUM_PLAYERS Or DPNENUM_GROUPS))
    gi = A.GetGroupInfo(gid, 0)
    Lg "gi " & gi.Name & " " & gi.lGroupFlags & " " & E()
    h = A.AddPlayerToGroup(gid, bob, 0)
    Lg "addp " & (h <> 0) & " " & E()
    Wait 500
    Lg "members " & A.GetCountGroupMembers(gid, 0) & " " & (A.GetGroupMember(1, gid) = bob) & " " & B.GetCountGroupMembers(gid, 0) & " " & E()
    h = A.SendTo(gid, Msg(10, "to grp"), 0, DPNSEND_NOLOOPBACK)
    Lg "send5 " & (h <> 0) & " " & E()
    Wait 500
    h = A.RemovePlayerFromGroup(gid, bob, 0)
    Lg "remp " & E()
    Wait 500
    h = A.DestroyGroup(gid, 0)
    Lg "destg " & E()
    Wait 500
    ' player info
    pi.Name = "Bobby"
    B.SetPeerInfo pi, 0
    Lg "rename " & E()
    Wait 500
    pi = A.GetPeerInfo(bob, 0)
    Lg "renamed " & pi.Name & " " & E()
    ' a rejected connection
    SA.Reject = True
    pi.Name = "Carl"
    C.SetPeerInfo pi, DPNOP_SYNC
    C.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connectC " & E()
    Wait 1500
    Players "C", C
    SA.Reject = False
    ' B leaves
    B.Close 0
    Lg "closeB " & E()
    Wait 800
    Players "A", A
    Players "B", B
    A.Close 0
    Lg "closeA " & E()
    Wait 500
    Players "A", A
    Lg "-----"
    Print #fo, SA.Log;
    Lg "-----"
    Print #fo, SB.Log;
    Lg "-----"
    Print #fo, SC.Log;
    Lg "end"
    A.UnRegisterMessageHandler: B.UnRegisterMessageHandler: C.UnRegisterMessageHandler
    Close #fo
    Unload FA: Unload FB: Unload FC
End Sub
Sub SetName(ByVal id As Long, nm As String)
    On Error Resume Next
    Names.Remove "k" & id
    Names.Add nm, "k" & id
End Sub
