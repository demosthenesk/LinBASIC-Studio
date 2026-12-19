Attribute VB_Name = "MCli"
Option Explicit
' Phase 54 oracle: the client of Mts54.dll - transactions on two databases (conn.txt: the connection strings of
' A and B, {APP} = the folder of the program), roles, object pooling
Private ph As String
Private csA As String, csB As String

Private Sub P(ByVal s As String)
    LogLine s
End Sub

Private Function Cnt(ByVal cs As String, ByVal k As String) As String
    On Error GoTo bad
    Dim cn As Object, rs As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open cs
    Set rs = cn.Execute("SELECT COUNT(*) FROM T WHERE K = '" & k & "'")
    Cnt = CStr(rs.Fields(0).Value)
    rs.Close
    cn.Close
    Exit Function
bad:
    Cnt = "err " & Err.Number
End Function

Private Sub Rows(ByVal k As String)
    P "  rows " & k & ": A=" & Cnt(csA, k) & " B=" & Cnt(csB, k)
End Sub

Private Function E() As String
    E = "err " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
End Function

Private Sub ReadConn()
    Dim f As Integer, s As String, n As Integer
    f = FreeFile
    Open App.Path & "\conn.txt" For Input As #f
    Do While Not EOF(f)
        Line Input #f, s
        s = Replace(s, "{APP}", App.Path)
        If Len(s) > 0 And Left$(s, 1) <> ";" Then
            n = n + 1
            If n = 1 Then csA = s
            If n = 2 Then csB = s
        End If
    Loop
    Close #f
End Sub

Private Sub Setup()
    Dim cn As Object, cs As Variant
    For Each cs In Array(csA, csB)
        Set cn = CreateObject("ADODB.Connection")
        cn.Open cs
        cn.Execute "DELETE FROM T"
        cn.Close
    Next
End Sub

' one call of a root (Work, or Nested with a child); released; the rows of both databases
Private Sub Root(ByVal k As String, ByVal how As String, Optional ByVal child As String, Optional ByVal childHow As String)
    Dim o As Object, r As String
    P "-- " & k & ": root " & how & IIf(child <> "", ", child " & child & " " & childHow, "")
    Set o = CreateObject("Mts54.CTx")
    On Error Resume Next
    If child = "" Then r = o.Work(csA, csB, k, how) Else r = o.Nested(csA, csB, k, child, childHow, how)
    If Err.Number Then r = E()
    On Error GoTo 0
    P "  call: " & r
    Set o = Nothing
    P "  released"
    Rows k
End Sub

Sub Main()
    Dim o As Object, o2 As Object, r As String, tc As Object, i As Integer, v As Variant
    ph = Command$
    On Error Resume Next
    Kill App.Path & "\log.txt"
    On Error GoTo 0
    ReadConn
    Setup
    P "== Phase 54 " & ph
    P "== transactions"
    Root "t01", "complete"
    Root "t02", "abort"
    Root "t03", "raise"
    Root "t04", "raiseonly"
    Root "t05", "none"
    Root "t06", "disable"
    Root "t07", "complete", "Mts54.CChild", "complete"
    Root "t08", "complete", "Mts54.CChild", "abort"
    Root "t09", "abort", "Mts54.CChild", "complete"
    Root "t10", "complete", "Mts54.CChild", "disable"
    Root "t11", "abort", "Mts54.CNewTx", "complete"
    Root "t12", "complete", "Mts54.CNewTx", "abort"
    Root "t13", "abort", "Mts54.CNoTx", "none"
    Root "t14", "complete", "*Mts54.CChild", "complete"
    Root "t15", "abort", "*Mts54.CChild", "complete"
    Root "t16", "complete", "Mts54.CChild", "raise"

    On Error Resume Next
    P "-- t17: two calls, DisableCommit then EnableCommit + SetComplete"
    Set o = CreateObject("Mts54.CTx")
    r = o.Work(csA, csB, "t17", "disable"): Q r
    r = o.Flags("enable"): Q r
    r = o.Flags("complete"): Q r
    Set o = Nothing
    P "  released"
    Rows "t17"

    P "-- t18: the flags"
    Set o = CreateObject("Mts54.CTx")
    For Each v In Array("none", "disable", "enable")
        r = o.Flags(v): Q v & ": " & r
    Next
    r = o.State(False, 1): Q "State(False, 1): " & r
    r = o.State(False, 0): Q "State(False, 0): " & r
    r = o.State(True, 0): Q "State(True, 0): " & r
    r = o.Flags("abort"): Q "abort: " & r
    Set o = Nothing
    P "  released"

    P "-- t19: BeginTrans of a connection of the transaction, then SetAbort"
    Set o = CreateObject("Mts54.CTx")
    r = o.OwnTrans(csA, "t19"): Q r
    r = o.Flags("abort"): Q r
    Set o = Nothing
    Rows "t19"

    For Each v In Array("t20", "t21", "t22")
        P "-- " & v & ": TransactionContext" & IIf(v = "t21", ", Abort", ", Commit") & IIf(v = "t22", ", a child votes abort", "")
        Set tc = CreateObject("TxCtx.TransactionContext")
        If Err.Number Then P "  " & E(): Err.Clear
        Set o = tc.CreateInstance("Mts54.CChild")
        If Err.Number Then P "  " & E(): Err.Clear
        r = o.Store(csA, v, IIf(v = "t22", "abort", "none")): Q r
        Set o2 = tc.CreateInstance("Mts54.CChild")
        r = o2.Store(csB, v, "none"): Q r
        If v = "t21" Then tc.Abort Else tc.Commit
        P "  " & IIf(v = "t21", "Abort", "Commit") & " " & IIf(Err.Number, E(), "ok")
        Err.Clear
        Set o = Nothing: Set o2 = Nothing: Set tc = Nothing
        Rows v
    Next

    P "-- t23: an object without a transaction"
    Set o = CreateObject("Mts54.CNoTx")
    r = o.Store(csA, "t23", "abort"): Q r
    Rows2 "t23", o
    Set o = Nothing
    P "  released"
    On Error GoTo 0

    P "== roles"
    Roles
    P "== pooling"
    Pool
    P "== end"
    Normalize
End Sub

' a result of a call (or the error of it)
Private Sub Q(ByVal r As String)
    If Err.Number Then P "  call: " & E() Else P "  call: " & r
    Err.Clear
End Sub

' the rows while the object is still there (no transaction holds them)
Private Sub Rows2(ByVal k As String, o As Object)
    P "  rows " & k & " (object kept): A=" & Cnt(csA, k) & " B=" & Cnt(csB, k)
End Sub

Private Sub Roles()
    Dim o As Object
    On Error Resume Next
    Set o = CreateObject("Mts54.CSec")
    If Err.Number Then P "  CSec " & E(): Exit Sub
    P "  Roles: " & o.Roles
    If Err.Number Then P "  Roles " & E()
    Err.Clear
    P "  Names: " & o.Names
    If Err.Number Then P "  Names " & E()
    Err.Clear
    P "  CallCtx: " & o.CallCtx
    If Err.Number Then P "  CallCtx " & E()
    Err.Clear
    Set o = Nothing
    Set o = CreateObject("Mts54.CLocked")
    If Err.Number Then
        P "  CLocked: " & E()
    Else
        P "  CLocked: made"
        P "  CLocked.Hello: " & o.Hello
        If Err.Number Then P "  CLocked.Hello " & E()
    End If
    Err.Clear
    Set o = Nothing
End Sub

Private Sub Pool()
    Dim pp(1 To 4) As Object, i As Integer, t As Single, r As String
    On Error Resume Next
    For i = 1 To 4
        t = Timer
        Set pp(i) = CreateObject("Mts54.CPool")
        If Err.Number Then
            P "  new " & i & ": " & E() & IIf(Timer - t > 1, " (waited)", "")
        Else
            r = pp(i).Hit(False): Q "new " & i & ": " & r
        End If
        Err.Clear
    Next
    P "  p1 released"
    Set pp(1) = Nothing
    Set pp(4) = CreateObject("Mts54.CPool")
    If Err.Number Then P "  new 4: " & E() Else r = pp(4).Hit(False): Q "new 4: " & r
    Err.Clear
    r = pp(2).Hit(True): Q "p2 Hit(True): " & r
    r = pp(2).Hit(False): Q "p2 Hit(False): " & r
    r = pp(3).Hit(True): Q "p3 Hit(True): " & r
    r = pp(4).Hit(False): Q "p4 Hit(False): " & r
    For i = 1 To 4
        Set pp(i) = Nothing
    Next
    P "  all released"
    Set pp(1) = CreateObject("Mts54.CPool")
    r = pp(1).Hit(True): Q "new again: " & r
    Set pp(1) = Nothing
    If Err.Number Then P "  " & E()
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

Private Sub Normalize()
    Dim f As Integer, s As String, all As String
    f = FreeFile
    Open App.Path & "\log.txt" For Input As #f
    Do While Not EOF(f)
        Line Input #f, s
        all = all & s & vbCrLf
    Loop
    Close #f
    f = FreeFile
    Open App.Path & "\out_" & ph & ".txt" For Output As #f
    Print #f, all;
    Close #f
    If ph = "" Or ph = "lib" Then           ' the expected output of tests/comp/c_mts54
        If Dir(App.Path & "\..\expected", vbDirectory) = "" Then MkDir App.Path & "\..\expected"
        f = FreeFile
        Open App.Path & "\..\expected\c_mts54.txt" For Output As #f
        Print #f, all;
        Close #f
    End If
End Sub
