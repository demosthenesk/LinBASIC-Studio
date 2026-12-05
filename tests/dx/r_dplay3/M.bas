Attribute VB_Name = "M"
' Phase 20.4 rd43: DirectPlay 8 - a server and two clients (DirectPlay8Server, DirectPlay8Client) over TCP/IP in one
' program; EnumHosts with a port; a password; a full session; a connection to a port no one listens on; Cancel
Public dx As New DirectX8, fo As Integer
Public Names As New Collection, Found As Boolean, HostUrl As String, DevUrl As String
Public Const AppGuid = "{6E5D7B2C-1A2B-4C3D-9E8F-0123456789AC}"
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
Sub SetName(ByVal id As Long, nm As String)
    On Error Resume Next
    Names.Remove "k" & id
    Names.Add nm, "k" & id
    Err.Clear
End Sub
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
    Close #fo
    On Error Resume Next
    Dim S As DirectPlay8Server, K As DirectPlay8Client, K2 As DirectPlay8Client, P As DirectPlay8Peer
    Dim SS As FS, SK As FK, SL As FL, SP As FP
    Set SS = FS: Set SK = FK: Set SL = FL: Set SP = FP
    Set S = dx.DirectPlayServerCreate: Set K = dx.DirectPlayClientCreate: Set K2 = dx.DirectPlayClientCreate
    Set P = dx.DirectPlayPeerCreate
    SS.Tg = "S": SS.Kind = 1: Set SS.SV = S
    SK.Tg = "K": SK.Kind = 2: Set SK.CL = K
    SL.Tg = "L": SL.Kind = 2: Set SL.CL = K2
    SP.Tg = "P": SP.Kind = 0: Set SP.P = P
    S.RegisterMessageHandler SS
    K.RegisterMessageHandler SK
    K2.RegisterMessageHandler SL
    P.RegisterMessageHandler SP
    Lg "reg " & E()
    Dim pi As DPN_PLAYER_INFO, ad As DPN_APPLICATION_DESC, d2 As DPN_APPLICATION_DESC, h As Long
    pi.Name = "Srv": pi.lInfoFlags = DPNINFO_NAME
    S.SetServerInfo pi, DPNOP_SYNC
    Lg "srvinfo " & E()
    ad.guidApplication = AppGuid: ad.SessionName = "CS": ad.lMaxPlayers = 3
    ad.lFlags = DPNSESSION_CLIENT_SERVER Or DPNSESSION_REQUIREPASSWORD: ad.Password = "pw"
    S.Host ad, Addr("", 2397), 0
    Lg "host " & E()
    Wait 300
    ad = S.GetApplicationDesc(0)
    Lg "appdesc " & E() & " " & ad.lSize & " " & ad.SessionName & " " & ad.lCurrentPlayers & "/" & ad.lMaxPlayers & " " & ad.lFlags & " [" & ad.Password & "]"
    Lg "count " & S.GetCountPlayersAndGroups(DPNENUM_PLAYERS) & " " & E()
    ' enumeration with the port
    d2.guidApplication = AppGuid
    h = K.EnumHosts(d2, Addr("127.0.0.1", 2397), Addr("", 0), 1, 0, 1000, 0, ByVal 0&, 0)
    Lg "enum " & (h <> 0) & " " & E()
    Wait 1500
    Lg "found " & Found & " [" & HostUrl & "]"
    ' a wrong password
    Dim ha As DirectPlay8Address, da As DirectPlay8Address
    Set ha = Addr("127.0.0.1", 2397): Set da = Addr("", 0)
    pi.Name = "Kay"
    K.SetClientInfo pi, DPNOP_SYNC
    Lg "clinfo " & E()
    d2.Password = "bad"
    K.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connect1 " & E()
    Wait 1500
    d2.Password = "pw"
    K.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connect2 " & E()
    Wait 1500
    ad = K.GetApplicationDesc(0)
    Lg "appdescK " & E() & " " & ad.SessionName & " " & ad.lCurrentPlayers & "/" & ad.lMaxPlayers & " " & ad.lFlags & " [" & ad.Password & "]"
    pi = K.GetServerInfo(0)
    Lg "srvinfoK " & pi.Name & " " & pi.lPlayerFlags & " " & E()
    pi.Name = "Lee"
    K2.SetClientInfo pi, DPNOP_SYNC
    K2.Connect d2, ha, da, 0, ByVal 0&, 0
    Lg "connect3 " & E()
    Wait 1000
    Dim n As Long, k1 As Long, id As Long, s1 As String
    n = S.GetCountPlayersAndGroups(DPNENUM_PLAYERS)
    s1 = "S players " & n & ":"
    For k1 = 1 To n
        id = S.GetPlayerOrGroup(k1)
        pi = S.GetClientInfo(id, 0)
        s1 = s1 & " " & pi.Name & "/" & pi.lPlayerFlags & "/" & Hex(Err.Number)
        Err.Clear
    Next
    Lg s1
    Dim kay As Long, lee As Long
    For k1 = 1 To n
        id = S.GetPlayerOrGroup(k1)
        pi = S.GetClientInfo(id, 0)
        If pi.Name = "Kay" Then kay = id
        If pi.Name = "Lee" Then lee = id
    Next
    Err.Clear
    ' sends
    h = K.Send(Msg(1, "to server"), 0, 0)
    Lg "send1 " & (h <> 0) & " " & E()
    Wait 400
    h = S.SendTo(kay, Msg(2, "to kay"), 0, 0)
    Lg "send2 " & (h <> 0) & " " & E()
    Wait 400
    h = S.SendTo(DPNID_ALL_PLAYERS_GROUP, Msg(3, "to all"), 0, 0)
    Lg "send3 " & (h <> 0) & " " & E()
    Wait 400
    Dim gi As DPN_GROUP_INFO, gid As Long
    gi.Name = "G": gi.lInfoFlags = DPNINFO_NAME
    h = S.CreateGroup(gi, DPNCREATEGROUP_SYNC)
    Lg "group " & E()
    Wait 300
    Lg "counts " & S.GetCountPlayersAndGroups(DPNENUM_GROUPS) & " " & E()
    ' the server drops a client
    S.DestroyClient lee, 0, ByVal 0&, 0
    Lg "destroy " & E()
    Wait 800
    K.Close 0
    Lg "closeK " & E()
    Wait 800
    Lg "S count " & S.GetCountPlayersAndGroups(DPNENUM_PLAYERS) & " " & E()
    ' a full session (max 2, the host and one)
    Dim pd As DPN_APPLICATION_DESC, P2 As DirectPlay8Peer
    pd.guidApplication = AppGuid: pd.SessionName = "Full": pd.lMaxPlayers = 1
    pi.Name = "Pat"
    P.SetPeerInfo pi, DPNOP_SYNC
    P.Host pd, Addr("", 2396), 0
    Lg "phost " & E()
    Wait 300
    Set P2 = dx.DirectPlayPeerCreate
    P2.RegisterMessageHandler SK
    SK.Tg = "Q": SK.Kind = 0: Set SK.P = P2
    P2.Connect d2, Addr("127.0.0.1", 2396), Addr("", 0), 0, ByVal 0&, 0
    Lg "pconnect " & E()
    Wait 1500
    ' nobody listens
    Dim P3 As DirectPlay8Peer
    Set P3 = dx.DirectPlayPeerCreate
    P3.RegisterMessageHandler SL
    SL.Tg = "R": SL.Kind = 0: Set SL.P = P3
    P3.Connect d2, Addr("127.0.0.1", 2391), Addr("", 0), 0, ByVal 0&, 0
    Lg "nconnect " & E()
    Wait 6000
    ' an enumeration cancelled
    h = P3.EnumHosts(d2, Addr("127.0.0.1", 2391), Addr("", 0), -1, 0, -1, 0, ByVal 0&, 0)
    Lg "enum2 " & (h <> 0) & " " & E()
    Wait 500
    P3.CancelAsyncOperation h, 0
    Lg "cancel " & E()
    Wait 500
    P.Close 0: P2.Close 0: P3.Close 0
    S.Close 0
    Lg "closeS " & E()
    Wait 800
    Lg "-----"
    Lg SS.Log
    Lg "-----"
    Lg SK.Log
    Lg "-----"
    Lg SL.Log
    Lg "-----"
    Lg SP.Log
    Lg "end"
    Unload FS: Unload FK: Unload FL: Unload FP
End Sub
