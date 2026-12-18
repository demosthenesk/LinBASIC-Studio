Attribute VB_Name = "ModInd"
Option Explicit
' d_rep53i (Phase 53 part 3): indirect synchronization - JRO Synchronize "Synchronizer", type, jrSyncModeIndirect between
' a replica its Synchronizer manages (m.mdb) and one another Synchronizer manages (r.mdb), through their dropboxes: the rows
' both ways, a conflict, a delete, export / import only, the generations and the exchange logs (MSysExchangeLog) of both.
' ind.txt (App.Path): the folder of m.mdb, the folder of r.mdb, the name of r's Synchronizer, how long to wait (seconds).
' m.mdb and r.mdb are the fixtures m0.mdb and r0.mdb (made by "Rep53i mkfix" and given to the Synchronizers to manage),
' put there before the program runs. Expected: the output of VB6 with Replication Manager 4.0's Synchronizers on Win7
' (m) and WinXP (r) (VB-TESTS/DEV-53/i2).
Private gF As Integer
Private P As String, M As String, R As String, Partner As String, WaitS As Long

Private Sub L(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then L "  err " & lbl & ": " & Err.Number & " [" & Replace(Err.Description, vbCrLf, " ") & "] " & Err.Source
    Err.Clear
End Sub

Private Sub Rows(ByVal path As String, ByVal lbl As String)
    Dim db As DAO.Database, rs As DAO.Recordset, s As String
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path)
    If Err.Number <> 0 Then E "open " & lbl: Exit Sub
    Set rs = db.OpenRecordset("SELECT ID, Name, N FROM T ORDER BY ID", dbOpenSnapshot)
    s = "  " & lbl & " T:"
    Do While Not rs.EOF
        s = s & " " & rs!ID & "/" & rs!Name & "/" & rs!N
        rs.MoveNext
    Loop
    L s
    E "rows " & lbl
    db.Close
End Sub

' the rows of the exchange log; -1 while an exchange is not finished (the Status of its row 1)
Private Function XCount(ByVal path As String) As Long
    Dim db As DAO.Database, rs As DAO.Recordset
    On Error Resume Next
    XCount = -1
    Set db = DBEngine.OpenDatabase(path)
    If Err.Number <> 0 Then Err.Clear: Exit Function
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS c FROM MSysExchangeLog", dbOpenSnapshot)
    XCount = rs!c
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS c FROM MSysExchangeLog WHERE Status = 1", dbOpenSnapshot)
    If rs!c > 0 Then XCount = -1
    rs.Close
    db.Close
    Err.Clear
End Function

Private Sub Info(ByVal path As String, ByVal lbl As String)
    Dim db As DAO.Database, rs As DAO.Recordset, s As String, n As Long
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path)
    If Err.Number <> 0 Then E "open " & lbl: Exit Sub
    Set rs = db.OpenRecordset("SELECT * FROM MSysExchangeLog ORDER BY StartTime", dbOpenSnapshot)
    Do While Not rs.EOF
        L "  " & lbl & " xlog: type=" & rs!ExchangeType & " here=" & rs!InitiatedHere & " status=" & rs!Status & " transport=" & rs!TransportType & "/" & rs!ActualTransportType & " ins=" & rs!RowsInserted & " upd=" & rs!RowsUpdated & " del=" & rs!RowsDeleted & " sent=" & rs!RowsSent & " tombstones=" & rs!TombstonesSent & " side=" & rs!SideTableRows & " errors=" & rs!ErrorsGenerated & " scheduled=" & rs!Scheduled & " schema=" & rs!SchemaChangesSent & "/" & rs!SchemaChangesReceived
        rs.MoveNext
    Loop
    E "xlog " & lbl
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS c FROM MSysGenHistory", dbOpenSnapshot)
    s = "  " & lbl & " generations=" & rs!c
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS c FROM MSysReplicas", dbOpenSnapshot)
    s = s & " replicas=" & rs!c
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS c FROM MSysTranspAddress", dbOpenSnapshot)
    s = s & " transporters=" & rs!c
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS c FROM MSysTombstone", dbOpenSnapshot)
    s = s & " tombstones=" & rs!c
    n = -1
    Set rs = db.OpenRecordset("SELECT COUNT(*) AS c FROM T_Conflict", dbOpenSnapshot)
    If Err.Number = 0 Then n = rs!c Else Err.Clear
    L s & " conflicts=" & n
    E "info " & lbl
    db.Close
End Sub

Private Sub Ex(ByVal path As String, ByVal sql As String)
    Dim db As DAO.Database
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path)
    db.Execute sql, dbFailOnError
    E "execute " & sql
    db.Close
End Sub

' JRO's indirect Synchronize gives the exchange to the Synchronizers: wait until both replicas logged it
Private Sub Ind(ByVal target As String, ByVal ty As Long, ByVal lbl As String)
    Dim rp As Object, xm As Long, xr As Long, t As Single, ok As Boolean
    On Error Resume Next
    t = Timer
    Do
        DoEvents
        xm = XCount(M): xr = XCount(R)
    Loop While (xm < 0 Or xr < 0) And Abs(Timer - t) < WaitS
    Set rp = CreateObject("JRO.Replica")
    rp.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & M
    rp.Synchronize target, ty, 1
    If Err.Number <> 0 Then E lbl: Set rp = Nothing: Exit Sub
    Set rp = Nothing
    t = Timer
    Do
        DoEvents
        If XCount(M) > xm And XCount(R) > xr Then ok = True: Exit Do
    Loop While Abs(Timer - t) < WaitS
    L "  " & lbl & ": " & IIf(ok, "done", "no exchange")
End Sub

Sub Main()
    Dim db As DAO.Database, f As Integer, a(3) As String, i As Integer
    On Error Resume Next
    If Left$(Command$, 6) = "mkfix " Then
        ' the fixtures: m (the Design Master) and r, made here; then each Synchronizer is given its replica to manage
        a(0) = Mid$(Command$, 7)
        Kill a(0) & "\m.mdb"
        Kill a(0) & "\r.mdb"
        Err.Clear
        Set db = DBEngine.CreateDatabase(a(0) & "\m.mdb", dbLangGeneral, dbVersion40)
        db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30), N LONG)"
        db.Execute "INSERT INTO T VALUES (1, 'one', 1)"
        db.Execute "INSERT INTO T VALUES (2, 'two', 2)"
        db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
        db.MakeReplica a(0) & "\r.mdb", "partner"
        db.Close
        Exit Sub
    End If
    P = App.Path & "\"
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    f = FreeFile
    Open P & "ind.txt" For Input As #f
    For i = 0 To 3
        Line Input #f, a(i)
    Next
    Close #f
    M = a(0) & "\m.mdb": R = a(1) & "\r.mdb": Partner = a(2): WaitS = Val(a(3))
    gF = FreeFile
    Open P & "expected\d_rep53i.txt" For Output As #gF

    L "== 1 the replicas: m (managed here), r (managed by the partner's Synchronizer)"
    Rows M, "m"
    Rows R, "r"
    Info M, "m"
    Info R, "r"

    L "== 2 changes on both sides, an indirect exchange (jrSyncTypeImpExp)"
    Ex M, "UPDATE T SET Name = 'M-1' WHERE ID = 1"
    Ex R, "INSERT INTO T (ID, Name, N) VALUES (3, 'R-3', 3)"
    Ind Partner, 3, "sync 2"
    Rows M, "m"
    Rows R, "r"
    Info M, "m"
    Info R, "r"

    L "== 3 a conflict"
    Ex M, "UPDATE T SET Name = 'M-2', N = 20 WHERE ID = 2"
    Ex R, "UPDATE T SET Name = 'R-2', N = 21 WHERE ID = 2"
    Ind Partner, 3, "sync 3"
    Rows M, "m"
    Rows R, "r"
    Info M, "m"
    Info R, "r"

    L "== 4 a delete there, an insert here"
    Ex R, "DELETE FROM T WHERE ID = 3"
    Ex M, "INSERT INTO T (ID, Name, N) VALUES (4, 'M-4', 4)"
    Ind Partner, 3, "sync 4"
    Rows M, "m"
    Rows R, "r"
    Info M, "m"
    Info R, "r"

    L "== 5 export only, import only"
    Ex M, "UPDATE T SET N = 100 WHERE ID = 1"
    Ex R, "UPDATE T SET N = 400 WHERE ID = 4"
    Ind Partner, 1, "export 5"
    Rows M, "m"
    Rows R, "r"
    Ind Partner, 2, "import 5"
    Rows M, "m"
    Rows R, "r"
    Info M, "m"
    Info R, "r"

    L "== 6 errors"
    Ind "NOSUCHSYNC", 3, "no such Synchronizer"
    Ind R, 3, "a path, indirect"
    Rows M, "m"
    L "== end"
    Close #gF
End Sub
