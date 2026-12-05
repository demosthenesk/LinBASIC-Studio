Attribute VB_Name = "M"
' Phase 20.7 rd64 (r_dvoice): DirectPlay Voice in one program - the codecs of the list, the errors of the members
' before a session, a forwarding session with server-controlled targets and a peer session (a server and a client of
' one peer, half duplex: no microphone). The oracle ran on Windows XP (Windows 7 has no DirectPlay Voice: the Create
' members give Nothing there)
Public dx As New DirectX8, P As DirectPlay8Peer
Public Const AppGuid = "{7E5D7B2C-1A2B-4C3D-9E8F-0123456789AD}"
Public Const CT_ADPCM = "{699B52C1-A885-46A8-A308-97172419ADC7}", CT_PCM = "{8DE12FD4-7CB3-48CE-A7E8-9C47A22E8AC5}"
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
Sub Wait(ms As Long)
    Dim t As Single
    t = Timer
    Do While (Timer - t) * 1000 < ms
        DoEvents
        Sleep 10
    Loop
End Sub
Sub WaitFor(s As String, ms As Long)
    Dim t As Single
    t = Timer
    Do While (Timer - t) * 1000 < ms And InStr(FV.Log, s) = 0
        DoEvents
        Sleep 10
    Loop
End Sub
Function Me8(ByVal id As Long) As String
    Me8 = IIf(id = FV.MeId, "me", IIf(id = 0, "0", "other"))
End Function
Sub Desc(t As String, sd As DVSESSIONDESC)
    Lg t & " " & E() & " flags=" & sd.lFlags & " type=" & sd.lSessionType & " ct=" & sd.guidCT & " q=" & sd.lBufferQuality & " a=" & sd.lBufferAggressiveness
End Sub
Sub Targets(t As String, v As Variant)
    Dim s As String, i As Long, lb As Long, ub As Long
    s = t & " " & E() & " " & TypeName(v)
    On Error Resume Next
    If IsArray(v) Then
        lb = LBound(v): ub = UBound(v)
        If Err.Number Then
            s = s & " (no elements " & Err.Number & ")"
            Err.Clear
        Else
            s = s & " " & lb & ".." & ub
            For i = lb To ub
                s = s & " " & Me8(v(i))
            Next
        End If
    End If
    Lg s
End Sub
Sub Main()
    Dim c As DirectPlayVoiceClient8, sv As DirectPlayVoiceServer8, n As Long, i As Long, d As DVCOMPRESSIONINFO
    Dim cp As DVCAPS, sd As DVSESSIONDESC, so As DVSOUNDDEVICECONFIG, cc As DVCLIENTCONFIG, ad As DPN_APPLICATION_DESC
    Dim a As DirectPlay8Address, pi As DPN_PLAYER_INFO, tg() As Long, v As Variant
    On Error Resume Next
    Kill App.Path & "\out.txt"
    Err.Clear
    Set c = dx.DirectPlayVoiceClientCreate
    Set sv = dx.DirectPlayVoiceServerCreate
    Lg "create " & E() & " " & (c Is Nothing) & " " & (sv Is Nothing)
    n = c.GetCompressionTypeCount
    Lg "cts " & n & " " & E() & " server " & sv.GetCompressionTypeCount & " " & E()
    For i = 0 To n + 1
        d.guidType = "": d.strName = "": d.strDescription = "": d.lFlags = -1: d.lMaxBitsPerSecond = -1
        sv.GetCompressionType i, d, 0
        Lg "ct " & i & " " & E() & " " & d.guidType & " [" & d.strName & "] [" & d.strDescription & "] " & d.lFlags & " " & d.lMaxBitsPerSecond
    Next
    cp = c.GetCaps
    Lg "caps " & E() & " " & cp.lFlags
    ' before a session
    sd = sv.GetSessionDesc
    Desc "s desc0", sd
    sv.StopSession 0
    Lg "s stop0 " & E()
    sd.lSessionType = DVSESSIONTYPE_FORWARDING: sd.guidCT = CT_ADPCM
    sv.StartSession sd, 0
    Lg "s start0 " & E()
    sd = c.GetSessionDesc
    Desc "c desc0", sd
    c.Disconnect 0
    Lg "c disc0 " & E()
    ' a peer of a session of its own (127.0.0.1)
    Set P = dx.DirectPlayPeerCreate
    P.RegisterMessageHandler FK
    pi.Name = "Vh": pi.lInfoFlags = DPNINFO_NAME
    P.SetPeerInfo pi, DPNOP_SYNC
    Set a = dx.DirectPlayAddressCreate
    a.SetSP DP8SP_TCPIP
    a.AddComponentLong DPN_KEY_PORT, 2390
    ad.guidApplication = AppGuid: ad.SessionName = "Voice": ad.lMaxPlayers = 4: ad.lFlags = DPNSESSION_NODPNSVR
    P.Host ad, a, 0
    Lg "host " & E()
    For i = 1 To 200
        If P.GetCountPlayersAndGroups(DPNENUM_PLAYERS) > 0 Then Exit For
        Wait 10
    Next
    Err.Clear
    FV.MeId = P.GetPlayerOrGroup(1)
    Lg "me " & E() & " " & (FV.MeId <> 0)
    sv.Initialize P, 0
    Lg "s init " & E()
    c.StartClientNotification FV
    c.Initialize P, 0
    Lg "c init " & E()
    sd.lSessionType = DVSESSIONTYPE_FORWARDING: sd.guidCT = "": sd.lFlags = 0
    sv.StartSession sd, 0
    Lg "s start null " & E()
    sd.guidCT = "{00000000-1111-2222-3333-444444444444}"
    sv.StartSession sd, 0
    Lg "s start bad " & E()
    sd.lSessionType = DVSESSIONTYPE_FORWARDING: sd.guidCT = CT_ADPCM: sd.lFlags = DVSESSION_SERVERCONTROLTARGET
    sd.lBufferQuality = 0: sd.lBufferAggressiveness = 0
    sv.StartSession sd, 0
    Lg "s start " & E()
    sv.StartSession sd, 0
    Lg "s start2 " & E()
    sd = sv.GetSessionDesc
    Desc "s desc", sd
    so.lFlags = DVSOUNDCONFIG_HALFDUPLEX: so.hwndAppWindow = FV.hWnd
    cc.lFlags = DVCLIENTCONFIG_AUTOVOICEACTIVATED Or DVCLIENTCONFIG_AUTORECORDVOLUME
    cc.lThreshold = DVTHRESHOLD_UNUSED: cc.lPlaybackVolume = DVPLAYBACKVOLUME_DEFAULT
    c.Connect so, cc, 0
    Lg "c connect " & E()
    c.Connect so, cc, 0
    Lg "c connect2 " & E()
    WaitFor "ConnectResult", 15000
    Wait 1000
    sd = c.GetSessionDesc
    Desc "c desc", sd
    ReDim tg(0)
    tg(0) = 0
    c.SetTransmitTargets tg, 0
    Lg "c targets " & E()
    v = sv.GetTransmitTargets(FV.MeId, 0)
    Targets "s gettargets", v
    sv.SetTransmitTargets FV.MeId, tg, 0
    Lg "s targets " & E()
    sv.SetTransmitTargets 12345, tg, 0
    Lg "s targets bad " & E()
    Wait 500
    v = sv.GetTransmitTargets(FV.MeId, 0)
    Targets "s gettargets2", v
    v = c.GetTransmitTargets(0)
    Targets "c gettargets", v
    c.Disconnect 0
    Lg "c disc " & E()
    WaitFor "DisconnectResult", 10000
    c.Disconnect 0
    Lg "c disc2 " & E()
    sv.StopSession 0
    Lg "s stop " & E()
    sv.StopSession 0
    Lg "s stop2 " & E()
    Wait 500
    Lg "--- forwarding: the messages"
    Lg FV.Log
    FV.Log = ""
    ' peer, PCM, no host migration
    sd.lSessionType = DVSESSIONTYPE_PEER: sd.guidCT = CT_PCM: sd.lFlags = DVSESSION_NOHOSTMIGRATION
    sv.StartSession sd, 0
    Lg "s start peer " & E()
    sd = sv.GetSessionDesc
    Desc "s desc peer", sd
    c.Connect so, cc, 0
    Lg "c connect peer " & E()
    WaitFor "CreateVoicePlayer", 15000
    Wait 1000
    sd = c.GetSessionDesc
    Desc "c desc peer", sd
    ReDim tg(1)
    tg(0) = 12345: tg(1) = 0
    c.SetTransmitTargets tg, 0
    Lg "c targets bad " & E()
    ReDim tg(0)
    tg(0) = FV.MeId
    c.SetTransmitTargets tg, 0
    Lg "c targets me " & E()
    v = c.GetTransmitTargets(0)
    Targets "c gettargets peer", v
    v = sv.GetTransmitTargets(FV.MeId, 0)
    Targets "s gettargets peer", v
    c.Disconnect 0
    Lg "c disc peer " & E()
    WaitFor "DisconnectResult", 10000
    sv.StopSession 0
    Lg "s stop peer " & E()
    Wait 500
    Lg "--- peer: the messages"
    Lg FV.Log
    FV.Log = ""
    ' a session that ends under the client
    sd.lSessionType = DVSESSIONTYPE_PEER: sd.guidCT = CT_ADPCM: sd.lFlags = DVSESSION_NOHOSTMIGRATION
    sv.StartSession sd, 0
    Lg "s start 3 " & E()
    c.Connect so, cc, 0
    Lg "c connect 3 " & E()
    WaitFor "CreateVoicePlayer", 15000
    Wait 500
    sv.StopSession 0
    Lg "s stop 3 " & E()
    WaitFor "SessionLost", 5000
    Wait 500
    sd = c.GetSessionDesc
    Desc "c desc lost", sd
    c.Disconnect 0
    Lg "c disc lost " & E()
    Lg "--- lost: the messages"
    Lg FV.Log
    c.UnRegisterMessageHandler
    P.Close 0
    Lg "close " & E()
    Lg "end"
    Unload FK
    Unload FV
    End
End Sub
