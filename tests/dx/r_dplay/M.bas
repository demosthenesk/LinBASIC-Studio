Attribute VB_Name = "M"
' Phase 20.4 rd41: DirectPlay 8 of DirectX 8 - the buffers of DPLAYBUFFER_HELPER, DirectPlay8Address, the service
' providers and the caps of a peer, the errors of a peer that is not in a session
Public dx As New DirectX8, fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function ArrD(b() As Byte) As String
    Dim i As Long, s As String
    On Error Resume Next
    For i = LBound(b) To UBound(b)
        s = s & Right$("0" & Hex(b(i)), 2)
    Next
    If Err.Number Then s = "(err " & Err.Number & ")"
    Err.Clear
    ArrD = s
End Function
Function ArrB(b() As Byte) As String
    On Error Resume Next
    ArrB = LBound(b) & ".." & UBound(b)
    If Err.Number Then ArrB = "(err " & Err.Number & ")"
    Err.Clear
End Function
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim bf() As Byte, o As Long, lv As Long, i As Integer, y As Byte, s As String, d As Double
    L "bnd0 " & ArrB(bf)
    o = 99
    o = NewBuffer(bf)
    L "new " & o & " " & E() & " " & ArrB(bf)
    lv = 7: AddDataToBuffer bf, lv, 4, o
    L "addl " & o & " " & E() & " " & ArrB(bf) & " " & ArrD(bf)
    i = -2: AddDataToBuffer bf, i, 2, o
    L "addi " & o & " " & E() & " " & ArrB(bf)
    y = 200: AddDataToBuffer bf, y, 1, o
    L "addy " & o & " " & E() & " " & ArrB(bf)
    AddStringToBuffer bf, "Hello", o
    L "adds " & o & " " & E() & " " & ArrB(bf) & " " & ArrD(bf)
    AddStringToBuffer bf, "", o
    L "adds0 " & o & " " & E() & " " & ArrB(bf)
    AddStringToBuffer bf, "A" & ChrW(&H3A9) & "B", o
    L "addw " & o & " " & E() & " " & ArrB(bf) & " " & ArrD(bf)
    d = 1.5: AddDataToBuffer bf, d, 8, o
    L "addd " & o & " " & E() & " " & ArrB(bf)
    o = 0: lv = 0: i = 0: y = 0: d = 0
    GetDataFromBuffer bf, lv, 4, o
    L "getl " & lv & " " & o & " " & E()
    GetDataFromBuffer bf, i, 2, o
    L "geti " & i & " " & o & " " & E()
    GetDataFromBuffer bf, y, 1, o
    L "gety " & y & " " & o & " " & E()
    s = GetStringFromBuffer(bf, o)
    L "gets " & s & " " & Len(s) & " " & o & " " & E()
    s = GetStringFromBuffer(bf, o)
    L "gets0 [" & s & "] " & Len(s) & " " & o & " " & E()
    s = GetStringFromBuffer(bf, o)
    L "getw " & AscW(Mid$(s, 2, 1)) & " " & Len(s) & " " & o & " " & E()
    GetDataFromBuffer bf, d, 8, o
    L "getd " & d & " " & o & " " & E()
    GetDataFromBuffer bf, lv, 4, o
    L "getpast " & o & " " & E()
    o = 2
    GetDataFromBuffer bf, lv, 4, o
    L "getmid " & Hex(lv) & " " & o & " " & E()
    Dim b2() As Byte
    o = 0
    AddDataToBuffer b2, lv, 4, o
    L "addnew " & o & " " & E() & " " & ArrB(b2)
    o = 0
    s = GetStringFromBuffer(b2, o)
    L "getsbad [" & s & "] " & o & " " & E()
    ReDim b2(9)
    o = NewBuffer(b2)
    L "renew " & o & " " & E() & " " & ArrB(b2)

    ' addresses
    Dim a As DirectPlay8Address, a2 As DirectPlay8Address
    Set a = dx.DirectPlayAddressCreate
    L "addr " & E() & " " & (a Is Nothing)
    L "url0 [" & a.GetURL & "] " & E()
    L "n0 " & a.GetNumComponents & " " & E()
    L "sp0 [" & a.GetSP & "] " & E()
    a.SetSP DP8SP_TCPIP
    L "setsp " & E() & " [" & a.GetURL & "] " & a.GetNumComponents
    a.AddComponentString DPN_KEY_HOSTNAME, "localhost"
    L "host " & E() & " [" & a.GetURL & "]"
    a.AddComponentLong DPN_KEY_PORT, 2399
    L "port " & E() & " [" & a.GetURL & "] " & a.GetNumComponents
    L "gets " & a.GetComponentString(DPN_KEY_HOSTNAME) & " " & E()
    L "getl " & a.GetComponentLong(DPN_KEY_PORT) & " " & E()
    L "getls " & a.GetComponentString(DPN_KEY_PORT) & " " & E()
    L "getsl " & a.GetComponentLong(DPN_KEY_HOSTNAME) & " " & E()
    L "getx " & a.GetComponentLong("nothere") & " " & E()
    L "sp " & a.GetSP & " " & E()
    L "dev [" & a.GetDevice & "] " & E()
    a.AddComponentString DPN_KEY_HOSTNAME, "127.0.0.1"
    L "host2 " & E() & " [" & a.GetURL & "] " & a.GetNumComponents
    Set a2 = a.Duplicate
    L "dup " & E() & " [" & a2.GetURL & "]"
    a2.Clear
    L "clear " & E() & " [" & a2.GetURL & "] " & a2.GetNumComponents
    a2.BuildFromURL "x-directplay:/provider=%7BEBFE7BA0-628D-11D2-AE0F-006097B01411%7D;hostname=myhost;port=6000"
    L "build " & E() & " [" & a2.GetURL & "] " & a2.GetNumComponents & " " & a2.GetComponentString(DPN_KEY_HOSTNAME) & " " & a2.GetComponentLong(DPN_KEY_PORT)
    a2.BuildFromURL "garbage"
    L "bad " & E() & " [" & a2.GetURL & "]"
    a2.SetEqual a
    L "equal " & E() & " [" & a2.GetURL & "]"
    L "keys " & DPN_KEY_HOSTNAME & " " & DPN_KEY_PORT & " " & DPN_KEY_PROVIDER & " " & DPN_KEY_DEVICE & " " & DP8SP_TCPIP & " " & DPN_VALUE_TCPIPPROVIDER

    ' a peer
    Dim p As DirectPlay8Peer, n As Long, k As Long, sp As DPN_SERVICE_PROVIDER_INFO
    Set p = dx.DirectPlayPeerCreate
    L "peer " & E()
    n = p.GetCountServiceProviders
    L "nsp " & n & " " & E()
    For k = 1 To n
        sp = p.GetServiceProvider(k)
        L "sp" & k & " " & sp.Name & " " & sp.Guid & " " & sp.lFlags & " " & E()
    Next
    sp = p.GetServiceProvider(n + 1)
    L "spbad " & E()
    Dim c As DPN_CAPS
    c = p.GetCaps(0)
    L "caps " & E() & " " & c.lSize & " " & c.lFlags & " " & c.lConnectTimeout & " " & c.lConnectRetries & " " & c.lTimeoutUntilKeepAlive
    Dim spcp As DPN_SP_CAPS
    spcp = p.GetSPCaps(DP8SP_TCPIP, 0)
    L "spcaps " & E() & " " & spcp.lFlags & " " & spcp.lNumThreads & " " & spcp.lDefaultEnumCount & " " & spcp.lDefaultEnumRetryInterval & " " & spcp.lDefaultEnumTimeout & " " & spcp.lMaxEnumPayloadSize & " " & spcp.lBuffersPerThread & " " & spcp.lSystemBufferSize
    Dim ad As DPN_APPLICATION_DESC
    ad = p.GetApplicationDesc(0)
    L "appdesc " & E()
    L "count " & p.GetCountPlayersAndGroups(DPNENUM_PLAYERS) & " " & E()
    p.SendTo 0, bf, 0, 0
    L "send " & E()
    Dim pi As DPN_PLAYER_INFO
    pi.Name = "Me"
    pi.lInfoFlags = DPNINFO_NAME
    p.SetPeerInfo pi, DPNOP_SYNC
    L "setinfo " & E()
    pi = p.GetPeerInfo(0, 0)
    L "getinfo " & E()
    p.Close 0
    L "close " & E()
    p.Close 0
    L "close2 " & E()
    Dim cl As DirectPlay8Client, sv As DirectPlay8Server
    Set cl = dx.DirectPlayClientCreate
    L "client " & E() & " " & cl.GetCountServiceProviders
    Set sv = dx.DirectPlayServerCreate
    L "server " & E() & " " & sv.GetCountServiceProviders
    L "consts " & DPNID_ALL_PLAYERS_GROUP & " " & DPNSEND_NOLOOPBACK & " " & DPNSEND_SYNC & " " & DPNSEND_GUARANTEED & " " & DPNENUM_PLAYERS & " " & DPNENUM_GROUPS & " " & DPNPLAYER_LOCAL & " " & DPNPLAYER_HOST
    L "errs " & Hex(DPNERR_INVALIDPLAYER) & " " & Hex(DPNERR_NOCONNECTION) & " " & Hex(DPNERR_UNINITIALIZED) & " " & Hex(DPNERR_SESSIONFULL) & " " & Hex(DPNERR_CONNECTIONLOST) & " " & Hex(DPNERR_HOSTTERMINATEDSESSION) & " " & Hex(DPNERR_HOSTREJECTEDCONNECTION)
    L "end"
    Close #fo
End Sub
