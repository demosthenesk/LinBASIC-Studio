Attribute VB_Name = "M"
' Phase 20.6 rd55 (r_dplay4): DirectPlay 8 - host migration: three peers in one program over TCP/IP (127.0.0.1), the host of a
' session with DPNSESSION_MIGRATE_HOST closes; the others go on (HostMigrate, the new host, a send after it)
Public dx As New DirectX8, fo As Integer
Public Names As New Collection, Found As Boolean, HostUrl As String, DevUrl As String
Public Const AppGuid = "{5E5D7B2C-1A2B-4C3D-9E8F-0123456789AB}"
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Sub Lg(t As String)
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
        s = s & " " & pi.Name & "/" & pi.lPlayerFlags
    Next
    Lg s & " " & E()
End Sub
Function FindId(p As DirectPlay8Peer, nm As String) As Long
    Dim n As Long, k As Long, id As Long, pi As DPN_PLAYER_INFO
    On Error Resume Next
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
    On Error Resume Next
    Dim A As DirectPlay8Peer, B As DirectPlay8Peer, C As DirectPlay8Peer
    Dim SA As FA, SB As FB, SC As FC, h As Long, ad As DPN_APPLICATION_DESC, pi As DPN_PLAYER_INFO
    Set SA = FA: Set SB = FB: Set SC = FC
    Set A = dx.DirectPlayPeerCreate: Set B = dx.DirectPlayPeerCreate: Set C = dx.DirectPlayPeerCreate
    SA.Tg = "A": Set SA.P = A
    SB.Tg = "B": Set SB.P = B
    SC.Tg = "C": Set SC.P = C
    A.RegisterMessageHandler SA: B.RegisterMessageHandler SB: C.RegisterMessageHandler SC
    pi.lInfoFlags = DPNINFO_NAME
    pi.Name = "Alice": A.SetPeerInfo pi, DPNOP_SYNC
    pi.Name = "Bob": B.SetPeerInfo pi, DPNOP_SYNC
    pi.Name = "Carl": C.SetPeerInfo pi, DPNOP_SYNC
    ad.guidApplication = AppGuid: ad.SessionName = "Mig": ad.lMaxPlayers = 4: ad.lFlags = DPNSESSION_MIGRATE_HOST
    A.Host ad, Addr("", 2399), 0
    Lg "host " & E()
    Wait 500
    ad = A.GetApplicationDesc(0)
    Lg "flags " & ad.lFlags & " " & E()
    Dim d2 As DPN_APPLICATION_DESC
    d2.guidApplication = AppGuid
    h = B.EnumHosts(d2, Addr("127.0.0.1", 0), Addr("", 0), 2, 300, 1500, 0, ByVal 0&, 0)
    Lg "enum " & (h <> 0) & " " & E()
    Wait 2500
    Lg "found " & Found
    Dim ha As DirectPlay8Address, da As DirectPlay8Address
    Set ha = dx.DirectPlayAddressCreate: ha.BuildFromURL HostUrl
    Set da = dx.DirectPlayAddressCreate: da.BuildFromURL DevUrl
    B.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connectB " & E()
    Wait 1500
    C.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connectC " & E()
    Wait 1500
    Players "A", A
    Players "B", B
    Players "C", C
    ad = B.GetApplicationDesc(0)
    Lg "descB " & ad.lFlags & " " & ad.lCurrentPlayers & " " & E()
    ' the host goes
    A.Close 0
    Lg "closeA " & E()
    Wait 4000
    Players "B", B
    Players "C", C
    ad = B.GetApplicationDesc(0)
    Lg "descB " & ad.lFlags & " " & ad.lCurrentPlayers & " " & E()
    ad = C.GetApplicationDesc(0)
    Lg "descC " & ad.lFlags & " " & ad.lCurrentPlayers & " " & E()
    h = C.SendTo(DPNID_ALL_PLAYERS_GROUP, Msg(5, "after"), 0, DPNSEND_NOLOOPBACK)
    Lg "sendC " & (h <> 0) & " " & E()
    Wait 1000
    h = B.SendTo(DPNID_ALL_PLAYERS_GROUP, Msg(6, "newhost"), 0, DPNSEND_NOLOOPBACK)
    Lg "sendB " & (h <> 0) & " " & E()
    Wait 1000
    ' the new host goes too
    B.Close 0
    Lg "closeB " & E()
    Wait 4000
    Players "C", C
    C.Close 0
    Lg "closeC " & E()
    Lg "-----"
    Lg SA.Log
    Lg "-----"
    Lg SB.Log
    Lg "-----"
    Lg SC.Log
    Lg "end"
    A.UnRegisterMessageHandler: B.UnRegisterMessageHandler: C.UnRegisterMessageHandler
    Unload FA: Unload FB: Unload FC
End Sub
Sub SetName(ByVal id As Long, nm As String)
    On Error Resume Next
    Names.Remove "k" & id
    Names.Add nm, "k" & id
End Sub
