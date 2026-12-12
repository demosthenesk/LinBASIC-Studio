Attribute VB_Name = "MCli"
Option Explicit
' Phase 40 oracle: the client (a Standard EXE) of the objects of Mts40.dll; phase A without COM+, B in a
' library application, C in a server application (com.vbs)
Private ph As String

Private Sub P(ByVal s As String)
    LogLine s
End Sub

Private Sub T(o As Object, ByVal m As String)
    On Error Resume Next
    Select Case m
    Case "Done": o.Done
    Case "Abort": o.Abort
    Case "DisableC": o.DisableC
    Case "EnableC": o.EnableC
    End Select
    If Err.Number Then
        P "  " & m & ": err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
    Else
        P "  " & m & ": ok"
    End If
End Sub

Private Function V(o As Object, ByVal m As String) As String
    On Error Resume Next
    Dim s As String
    Select Case m
    Case "Info": s = o.Info
    Case "Inc": s = o.Inc
    Case "Safe": s = o.Safe
    Case "Sec": s = o.Sec
    Case "Spm": s = o.Spm
    Case "Fail": s = o.Fail
    End Select
    If Err.Number Then V = "err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")" Else V = s
End Function

Sub Main()
    Dim o As Object, r As Object, nm As Variant, c As Object
    ph = Command$
    If ph = "" Then ph = "B"
    On Error Resume Next
    Kill App.Path & "\log.txt"
    On Error GoTo 0
    P "== phase " & ph
    Set c = GetObjectContext()
    P "client: ctx Nothing=" & (c Is Nothing)
    On Error Resume Next
    GetObjectContext.SetComplete
    P "client: SetComplete err " & Err.Number & " " & Err.Description
    Err.Clear
    On Error GoTo 0
    For Each nm In Array("CPlain", "CNoTx", "CReq", "CUses", "CNewTx")
        P "-- " & nm
        Set o = CreateObject("Mts40." & nm)
        P "  created"
        P "  Info " & V(o, "Info")
        P "  Inc " & V(o, "Inc")
        P "  Inc " & V(o, "Inc")
        T o, "Done"
        P "  Inc " & V(o, "Inc")
        T o, "Abort"
        P "  Inc " & V(o, "Inc")
        T o, "DisableC"
        P "  Inc " & V(o, "Inc")
        T o, "EnableC"
        P "  Inc " & V(o, "Inc")
        P "  Safe " & V(o, "Safe")
        P "  Sec " & V(o, "Sec")
        Set o = Nothing
        P "  released"
    Next
    P "-- children of CReq"
    Set r = CreateObject("Mts40.CReq")
    P "  root " & r.Info
    P "  CreateInstance CUses " & r.Child("Mts40.CUses", 0, 0)
    P "  CreateObject CUses " & r.Child("Mts40.CUses", 1, 0)
    P "  New CHelper " & r.Child("", 2, 0)
    P "  CreateInstance CNewTx " & r.Child("Mts40.CNewTx", 0, 0)
    P "  CreateInstance CNoTx " & r.Child("Mts40.CNoTx", 0, 0)
    P "  CreateInstance CPlain " & r.Child("Mts40.CPlain", 0, 0)
    P "  root " & r.Info
    P "-- a child votes abort, the root completes"
    P "  child " & r.Child("Mts40.CUses", 0, 1)
    P "  root " & r.Info
    T r, "Done"
    P "  root " & V(r, "Info")
    Set r = Nothing
    P "-- a child completes, the root completes"
    Set r = CreateObject("Mts40.CReq")
    P "  child " & r.Child("Mts40.CUses", 0, 2)
    T r, "Done"
    Set r = Nothing
    P "-- a child disables commit, the root completes"
    Set r = CreateObject("Mts40.CReq")
    P "  child " & r.Child("Mts40.CUses", 0, 3)
    T r, "Done"
    Set r = Nothing
    P "-- the root aborts with an error"
    Set r = CreateObject("Mts40.CReq")
    P "  Fail " & V(r, "Fail")
    P "  Inc " & V(r, "Inc")
    Set r = Nothing
    P "-- shared properties"
    Set r = CreateObject("Mts40.CNoTx")
    P "  Spm " & V(r, "Spm")
    P "  Spm " & V(r, "Spm")
    Set r = Nothing
    Set r = CreateObject("Mts40.CReq")
    P "  Spm " & V(r, "Spm")
    Set r = Nothing
    Set r = CreateObject("Mts40.CPlain")
    P "  Spm " & V(r, "Spm")
    Set r = Nothing
    P "-- direct calls"
    Direct
    P "-- TransactionContext"
    TxCtx
    P "== end"
    Normalize
End Sub

Private Sub Direct()
    Dim r As Object, k As Integer, nm As Variant
    On Error Resume Next
    For Each nm In Array("CNoTx", "CReq")
        For k = 1 To 3
            Set r = CreateObject("Mts40." & nm)
            Err.Clear
            P "  " & nm & " Left1(" & k & ") " & r.Left1(k)
            If Err.Number Then P "    err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
            Err.Clear
            Set r = Nothing
        Next
    Next
    Set r = CreateObject("Mts40.CReq")
    P "  made, released without a call"
    Set r = Nothing
    Set r = CreateObject("Mts40.CReq")
    Err.Clear
    P "  child " & r.Child("Mts40.CUses", 0, 1)
    Err.Clear
    r.Done
    P "  Done err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
    Err.Clear
    r.Done
    P "  Done again err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
    Set r = Nothing
    Set r = CreateObject("Mts40.CReq")
    Err.Clear
    k = r.Fail
    P "  Fail err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
    Set r = Nothing
    Set r = CreateObject("Mts40.CNoTx")
    Err.Clear
    k = r.Fail
    P "  Fail (no transaction) err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
    Set r = Nothing
    Set r = CreateObject("Mts40.CReq")
    Err.Clear
    r.Abort
    P "  Abort err " & Err.Number
    Set r = Nothing
    Err.Clear
End Sub

Private Sub TxCtx()
    On Error GoTo bad
    Dim tc As Object, o As Object
    Set tc = CreateObject("TxCtx.TransactionContext")
    P "  made " & TypeName(tc)
    Set o = tc.CreateInstance("Mts40.CUses")
    P "  CUses " & o.Info
    tc.Commit
    P "  Commit ok"
    Set o = Nothing
    Set tc = Nothing
    Set tc = CreateObject("TxCtx.TransactionContext")
    Set o = tc.CreateInstance("Mts40.CReq")
    P "  CReq " & o.Info
    tc.Abort
    P "  Abort ok"
    Set o = Nothing
    Set tc = Nothing
    Exit Sub
bad:
    P "  err " & Err.Number & " " & Err.Description
End Sub

Private Sub LogLine(ByVal s As String)
    Dim f As Integer, n As Integer, t As Single
    On Error GoTo busy
again:
    f = FreeFile
    Open App.Path & "\log.txt" For Append As #f
    Print #f, s
    Close #f
    Exit Sub
busy:
    n = n + 1
    If n > 200 Then Exit Sub
    t = Timer
    Do While Timer - t < 0.02 And Timer >= t
    Loop
    Resume again
End Sub

' log.txt -> out_<phase>.txt: GUIDs as G1, G2 ... in the order they come
Private Sub Normalize()
    Dim f As Integer, s As String, all As String, guids As New Collection, i As Long, g As String, k As Long
    f = FreeFile
    Open App.Path & "\log.txt" For Input As #f
    Do While Not EOF(f)
        Line Input #f, s
        i = InStr(s, "{")
        Do While i > 0
            g = Mid$(s, i, 38)
            If Len(g) = 38 And Mid$(g, 38, 1) = "}" And Mid$(g, 10, 1) = "-" Then
                k = 0
                On Error Resume Next
                k = guids(g)
                On Error GoTo 0
                If k = 0 Then
                    guids.Add guids.Count + 1, g
                    k = guids.Count
                End If
                s = Left$(s, i - 1) & "G" & k & Mid$(s, i + 38)
            End If
            i = InStr(i + 1, s, "{")
        Loop
        all = all & s & vbCrLf
    Loop
    Close #f
    f = FreeFile
    Open App.Path & "\out_" & ph & ".txt" For Output As #f
    Print #f, all;
    Close #f
    If ph = "B" Then            ' the expected output of tests/comp/c_mts40 (a library application of COM+)
        If Dir(App.Path & "\..\expected", vbDirectory) = "" Then MkDir App.Path & "\..\expected"
        f = FreeFile
        Open App.Path & "\..\expected\c_mts40.txt" For Output As #f
        Print #f, all;
        Close #f
    End If
End Sub
