Attribute VB_Name = "M"
' Phase 20.6 rd56 (r_dlobby): DirectPlay 8 lobby - RegisterProgram, the local programs of a lobby client, UnRegisterProgram, the errors
Public dx As New DirectX8, fo As Integer
Public Const G1 = "{6B5C1A2E-0F3D-4E2A-9C1B-7D8E9F0A1B2C}"
Sub Lg(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Sub Progs(lc As DirectPlay8LobbyClient, g As String, tag As String)
    Dim n As Long, i As Long, ai As DPL_APPLICATION_INFO, s As String
    On Error Resume Next
    n = lc.GetCountLocalPrograms(g)
    s = tag & " count " & E()
    If g <> "" Then s = s & " " & n
    For i = 1 To n
        ai = lc.GetLocalProgram(i)
        If ai.guidApplication = G1 Then s = s & " [" & i & ":" & ai.ApplicationName & " " & ai.lNumRunning & " " & ai.lNumWaiting & " " & ai.lFlags & "]"
    Next
    Lg s & " " & E()
End Sub
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim la As DirectPlay8LobbiedApplication, lc As DirectPlay8LobbyClient, pd As DPL_PROGRAM_DESC, h As Long
    Set la = dx.DirectPlayLobbiedApplicationCreate
    Set lc = dx.DirectPlayLobbyClientCreate
    Lg "create " & E()
    h = la.RegisterMessageHandler(FL)
    Lg "reg la " & (h <> 0) & " " & E()
    lc.RegisterMessageHandler FL
    Lg "reg lc " & E()
    Progs lc, G1, "before"
    pd.guidApplication = G1: pd.ApplicationName = "LbTest"
    la.RegisterProgram pd, 0
    Lg "register noexe " & E()
    pd.ExecutableFilename = App.EXEName & ".exe": pd.ExecutablePath = App.Path
    la.RegisterProgram pd, 0
    Lg "register " & E()
    Progs lc, G1, "after"
    Progs lc, "", "all"
    Progs lc, "{00000000-0000-0000-0000-000000000001}", "other"
    Dim ai As DPL_APPLICATION_INFO
    ai = lc.GetLocalProgram(0)
    Lg "get0 " & E()
    la.RegisterProgram pd, 0
    Lg "register again " & E()
    pd.ApplicationName = "LbTest2": pd.Description = "d"
    la.RegisterProgram pd, 0
    Lg "register changed " & E()
    Progs lc, G1, "changed"
    Dim ci As DPL_CONNECT_INFO
    ci.guidApplication = "{00000000-0000-0000-0000-000000000002}"
    h = lc.ConnectApplication(ci, 1000, 0)
    Lg "connect unknown " & E()
    Dim bb(3) As Byte
    lc.Send 12345, bb, 4, 0
    Lg "send bad " & E()
    lc.ReleaseApplication 12345
    Lg "release bad " & E()
    la.SetAppAvailable True, 0
    Lg "available " & E()
    la.UpdateStatus 0, 1
    Lg "status " & E()
    Dim cs As DPL_CONNECTION_SETTINGS
    cs = la.GetConnectionSettings(0, 0)
    Lg "getcs " & E()
    la.UnRegisterProgram G1, 0
    Lg "unregister " & E()
    Progs lc, G1, "gone"
    la.UnRegisterProgram G1, 0
    Lg "unregister again " & E()
    la.Close
    Lg "close la " & E()
    lc.Close
    Lg "close lc " & E()
    Lg "-----"
    Print #fo, FL.Log;
    Lg "end"
    Close #fo
    Unload FL
End Sub
