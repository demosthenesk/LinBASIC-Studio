Attribute VB_Name = "ModSched"
Option Explicit
' d_rep53s (Phase 53 part 3): an exchange that a schedule begins. m.mdb (the fixture m1.mdb) has a row of MSysSchedule:
' its Synchronizer (W7SYNC) exchanges with r.mdb's (XPSYNC; the fixture r0.mdb) every quarter of an hour, so W7SYNC
' begins an indirect exchange when it starts. The program waits for it and shows both sides: MSysExchangeLog (Scheduled,
' ExchangeType 131076), MSysReplicas.LastScheduledExchange, the schedule's row (it replicates). ind.txt (App.Path): the
' folder of m.mdb, the folder of r.mdb, how long to wait (seconds). Expected: the output of VB6 with Replication Manager
' 4.0's Synchronizers on Win7 (m) and WinXP (r) (VB-TESTS/DEV-53/d_rep53s); LinBASIC: lbrdsd -Y for each.
Private gF As Integer
Private P As String, M As String, R As String, WaitS As Long

Private Sub L(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then L "  err " & lbl & ": " & Err.Number & " [" & Err.Description & "]"
    Err.Clear
End Sub

Private Function Done(ByVal path As String) As Boolean
    Dim db As DAO.Database, rs As DAO.Recordset
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path, False, True)
    If Err.Number <> 0 Then Err.Clear: Exit Function
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS C FROM MSysExchangeLog WHERE Scheduled = True AND Status = 2", dbOpenSnapshot)
    If Err.Number = 0 Then Done = rs!C > 0
    Err.Clear
    db.Close
End Function

Private Sub Info(ByVal path As String, ByVal lbl As String)
    Dim db As DAO.Database, rs As DAO.Recordset, st As Variant, s As String, k As Long
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path)
    If Err.Number <> 0 Then E "open " & lbl: Exit Sub
    Set rs = db.OpenRecordset("SELECT * FROM MSysExchangeLog ORDER BY StartTime", dbOpenSnapshot)
    Do While Not rs.EOF
        L "  " & lbl & " xlog: type=" & rs!ExchangeType & " here=" & rs!InitiatedHere & " scheduled=" & rs!Scheduled & " status=" & rs!Status & " transport=" & rs!TransportType & "/" & rs!ActualTransportType & " ins=" & rs!RowsInserted & " upd=" & rs!RowsUpdated & " del=" & rs!RowsDeleted & " sent=" & rs!RowsSent & " tombstones=" & rs!TombstonesSent
        If rs!Scheduled Then st = rs!StartTime
        rs.MoveNext
    Loop
    Set rs = db.OpenRecordset("SELECT r.Description, r.LastScheduledExchange, t.TransporterDescription FROM MSysReplicas AS r LEFT JOIN MSysTranspAddress AS t ON r.TransporterId = t.TransporterId ORDER BY r.Description, t.TransporterDescription", dbOpenSnapshot)
    Do While Not rs.EOF
        If IsNull(rs!LastScheduledExchange) Then
            s = "Null"
        ElseIf rs!LastScheduledExchange = st Then
            s = "the StartTime of the scheduled exchange"
        Else
            s = "another date"
        End If
        L "  " & lbl & " replica " & rs!Description & " (" & rs!TransporterDescription & "): LastScheduledExchange " & s
        rs.MoveNext
    Loop
    Set rs = db.OpenRecordset("SELECT s.*, l.TransporterDescription AS LocalName, t.TransporterDescription AS RemoteName FROM (MSysSchedule AS s LEFT JOIN MSysTranspAddress AS l ON s.LocalTransporterId = l.TransporterId) LEFT JOIN MSysTranspAddress AS t ON s.RemoteTransporterId = t.TransporterId", dbOpenSnapshot)
    k = 0
    Do While Not rs.EOF
        k = k + 1
        L "  " & lbl & " schedule: " & rs!LocalName & " -> " & rs!RemoteName & " disabled=" & rs!Disabled & " bytes=" & LenB(rs!Schedule & "") & " transport=" & rs!TransportType
        rs.MoveNext
    Loop
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS C FROM MSysGenHistory", dbOpenSnapshot)
    L "  " & lbl & " schedules=" & k & " generations=" & rs!C
    E "info " & lbl
    db.Close
End Sub

Sub Main()
    Dim f As Integer, a(2) As String, i As Integer, t As Single, ok As Boolean
    On Error Resume Next
    P = App.Path & "\"
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    f = FreeFile
    Open P & "ind.txt" For Input As #f
    For i = 0 To 2
        Line Input #f, a(i)
    Next
    Close #f
    M = a(0) & "\m.mdb": R = a(1) & "\r.mdb": WaitS = CLng(a(2))
    gF = FreeFile
    Open P & "expected\d_rep53s.txt" For Output As #gF
    L "== 1 the exchange the schedule begins"
    t = Timer
    Do
        ok = Done(M) And Done(R)
        If ok Then Exit Do
        Do While Timer - t < 2 And Timer >= t
            DoEvents
        Loop
        WaitS = WaitS - 2
        t = Timer
    Loop While WaitS > 0
    L "  done: " & ok
    L "== 2 the replica its Synchronizer manages (m) and the other one (r)"
    Info M, "m"
    Info R, "r"
    L "== end"
    Close #gF
End Sub
