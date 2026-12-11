Attribute VB_Name = "M"
' Phase 35 r_dp4l (VB6 oracle VB-TESTS/DEV-35 l1): DirectPlayLobby3 - the program registers itself as an application of DirectPlay, starts
' itself with RunApplication (the child: Command$ = "child"), the connection settings, the lobby messages both
' ways, the system messages of the lobby, Connect (the child creates the session of the settings), Unregister
Public dx As New DirectX7
Public Const APPG = "{7B35A001-1234-4C5D-8E9F-0A1B2C3D4E5F}"
Public Const DPLCONNECTION_CREATESESSION = 2
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Private Declare Function GetTickCount Lib "kernel32" () As Long
Sub L(ByVal file As String, t As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\" & file For Append As #f
    Print #f, t
    Close #f
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function MsgText(m As DirectPlayMessage) As String
    Dim s As String, v As Long
    On Error Resume Next
    s = m.ReadString: v = m.ReadLong
    MsgText = "[" & s & "] " & v
End Function
Function SysText(m As DirectPlayMessage) As String
    Dim k As Long, g As String
    On Error Resume Next
    k = m.ReadLong: g = m.ReadGuid
    SysText = "sys " & k & " size " & m.GetMessageSize & IIf(g = "{00000000-0000-0000-0000-000000000000}", " guid 0", " guid set")
End Function
Sub Child()
    Dim lob As DirectPlayLobby3, c As DirectPlayLobbyConnection, dp As DirectPlay4, m As DirectPlayMessage
    Dim fl As Long, i As Long, sd As DirectPlaySessionData, a As DirectPlayAddress, p As Long, n As Long
    On Error Resume Next
    Set lob = dx.DirectPlayLobbyCreate
    Set c = lob.GetConnectionSettings(0)
    L "child.txt", "settings " & E()
    L "child.txt", "flags " & c.GetFlags & " sp " & c.GetGuidSP & " names " & c.GetPlayerShortName & "/" & c.GetPlayerLongName & " " & E()
    Set sd = c.GetSessionDesc
    L "child.txt", "desc [" & sd.GetSessionName & "] app " & sd.GetGuidApplication & " max " & sd.GetMaxPlayers & " " & E()
    Set a = c.GetAddress
    a.GetAddress p, n
    L "child.txt", "address size " & n & " " & E()
    Set m = lob.CreateMessage
    m.WriteString "hello lobby"
    m.WriteLong 1
    lob.SendLobbyMessage 0, 0, m: L "child.txt", "send " & E()
    For i = 1 To 100
        Set m = Nothing
        Set m = lob.ReceiveLobbyMessage(0, fl)
        If Err.Number = 0 Then L "child.txt", "got " & fl & " " & MsgText(m): Exit For
        Err.Clear
        DoEvents: Sleep 50
    Next
    Set dp = lob.Connect(0)
    L "child.txt", "connect " & E() & " " & TypeName(dp)
    Dim sq As DirectPlaySessionData
    Set sq = dp.CreateSessionData
    dp.GetSessionDesc sq
    L "child.txt", "session [" & sq.GetSessionName & "] max " & sq.GetMaxPlayers & " " & E()
    p = dp.CreatePlayer(c.GetPlayerShortName, c.GetPlayerLongName, 0, 0): L "child.txt", "player " & E()
    Set m = lob.CreateMessage
    m.WriteString "bye"
    m.WriteLong 2
    lob.SendLobbyMessage 0, 0, m: L "child.txt", "send bye " & E()
    Sleep 500
    dp.Close: L "child.txt", "close " & E()
    L "child.txt", "end"
End Sub
Sub Main()
    If Command$ = "child" Then Child: Exit Sub
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Close #f
    f = FreeFile
    Open App.Path & "\child.txt" For Output As #f
    Close #f
    On Error Resume Next
    Dim lob As DirectPlayLobby3, ad As DPAPPLICATIONDESC2, la As DirectPlayEnumLocalApplications, i As Long, n As Long
    Dim c As DirectPlayLobbyConnection, sd As DirectPlaySessionData, id As Long, m As DirectPlayMessage, fl As Long, t0 As Long
    Dim exe As String, got As Long, ev As CEv, hev As Long
    Set lob = dx.DirectPlayLobbyCreate
    exe = App.EXEName
    If Dir(App.Path & "\" & exe & ".exe") <> "" Then exe = exe & ".exe"
    If Dir(App.Path & "\" & exe) = "" Then          ' (the name of the program of tests/dx/run_tests.py: prog, prog.exe)
        If Dir(App.Path & "\prog.exe") <> "" Then exe = "prog.exe" Else If Dir(App.Path & "\prog") <> "" Then exe = "prog"
    End If
    Set c = lob.GetConnectionSettings(0): L "out.txt", "settings of a program not lobbied " & E()
    ad.strApplicationName = "LB35 Lobby Test"
    ad.strGuid = APPG
    ad.strFilename = exe
    ad.strCommandLine = "child"
    ad.strPath = App.Path
    ad.strCurrentDirectory = App.Path
    ad.strDescription = "LinBASIC Phase 35"
    lob.RegisterApplication ad: L "out.txt", "register " & E()
    Set la = lob.GetDPEnumLocalApplications
    For i = 1 To la.GetCount
        If la.GetGuid(i) = APPG Then L "out.txt", "registered [" & la.GetName(i) & "] " & la.GetGuid(i) & " " & E()
    Next
    Dim dpx As DirectPlay4
    Set dpx = dx.DirectPlayCreate("")
    Set sd = dpx.CreateSessionData
    sd.SetGuidApplication APPG
    sd.SetSessionName "LB35 lobby session"
    sd.SetMaxPlayers 3
    Set c = lob.CreateConnectionData
    c.SetFlags DPLCONNECTION_CREATESESSION
    c.SetSessionDesc sd
    c.SetGuidSP "{36E95EE0-8577-11CF-960C-0080C7534E82}"
    c.SetPlayerShortName "Lobbied"
    c.SetPlayerLongName "Lobbied Player"
    L "out.txt", "connection " & E() & " flags " & c.GetFlags & " sp " & c.GetGuidSP
    Set ev = New CEv
    hev = dx.CreateEvent(ev)
    id = lob.RunApplication(c, hev): L "out.txt", "run " & E() & " " & IIf(id <> 0, "id", "0")
    If id = 0 Then lob.UnregisterApplication APPG: L "out.txt", "end": Exit Sub
    t0 = GetTickCount
    Do While GetTickCount - t0 < 30000
        Err.Clear
        Set m = Nothing
        Set m = lob.ReceiveLobbyMessage(id, fl)
        If Err.Number <> 0 Or m Is Nothing Then
            Err.Clear
            DoEvents: Sleep 50
        ElseIf m.GetMessageSize = 0 Then
            DoEvents: Sleep 50
        Else
            If (fl And 1) <> 0 Then
                L "out.txt", "got system " & fl & " " & SysText(m)
                n = m.GetMessageSize
                m.MoveToTop
                If m.ReadLong = 4 Then Exit Do
            Else
                L "out.txt", "got " & fl & " " & MsgText(m)
                m.MoveToTop
                If m.ReadString = "hello lobby" Then
                    Set m = lob.CreateMessage
                    m.WriteString "hello child"
                    m.WriteLong 3
                    lob.SendLobbyMessage 0, id, m: L "out.txt", "answer " & E()
                End If
            End If
        End If
    Loop
    Dim ln As String
    Sleep 500
    f = FreeFile
    Open App.Path & "\child.txt" For Input As #f
    Do While Not EOF(f)
        Line Input #f, ln
        L "out.txt", "child: " & ln
    Loop
    Close #f
    lob.UnregisterApplication APPG: L "out.txt", "unregister " & E()
    lob.UnregisterApplication APPG: L "out.txt", "unregister again " & E()
    L "out.txt", "end"
End Sub
