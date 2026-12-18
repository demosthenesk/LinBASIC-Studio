Attribute VB_Name = "ModNet"
Option Explicit
' d_rep53n (Phase 53 part 3): Internet synchronization - DAO Synchronize "http://...", dbRepSyncInternet and JRO
' Synchronize ..., jrSyncModeInternet with the replica an Internet Synchronizer manages (Replication Manager 4.0's on
' IIS: MSTRAI40 in the scripts folder, the dropbox for FTP / HTTP; LinBASIC's: lbrdsd -Y -w). inet.txt (App.Path)
' names the server: the folder of its replica, the host of its URLs, its Synchronizer (GUID, name), the dropbox's
' alias, the scripts' alias, its FS dropbox. The server's replica s.mdb is the fixture s0.mdb (made by "Rep53n mkfix")
' given to the Synchronizer to manage before the program runs; the replicas of it are made here, in App.Path.
' Expected: the output of VB6 (VB-TESTS/DEV-53/n2: Win7, IIS 7.5 + Replication Manager 4.0).
Private gF As Integer
Private P As String, Srv As String, Host As String, SyncId As String, SyncName As String, Drop As String, Scr As String, FsAddr As String

Private Sub L(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then L "  err " & lbl & ": " & Err.Number & " [" & Replace(Replace(Err.Description, Host, "<host>"), vbCrLf, " ") & "] " & Err.Source
    Err.Clear
End Sub

Private Function Url(ByVal fn As String) As String
    Url = "http://" & Host & "/" & Drop & "/" & fn
End Function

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

Private Sub DaoSync(ByVal path As String, ByVal target As String, ByVal ex As Long, ByVal lbl As String)
    Dim db As DAO.Database
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path)
    db.Synchronize target, ex
    If Err.Number = 0 Then L "  " & lbl & ": ok" Else E lbl
    db.Close
End Sub

Private Sub JroSync(ByVal path As String, ByVal target As String, ByVal ty As Long, ByVal md As Long, ByVal lbl As String)
    Dim r As Object
    On Error Resume Next
    Set r = CreateObject("JRO.Replica")
    r.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & path
    r.Synchronize target, ty, md
    If Err.Number = 0 Then L "  " & lbl & ": ok" Else E lbl
    Set r = Nothing
End Sub

Sub Main()
    Dim db As DAO.Database, S As String, f As Integer, a(7) As String, i As Integer
    On Error Resume Next
    If Left$(Command$, 6) = "mkfix " Then
        ' the fixture s0.mdb: a Design Master that the server's Synchronizer is then given to manage
        Set db = DBEngine.CreateDatabase(Mid$(Command$, 7), dbLangGeneral, dbVersion40)
        db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30), N LONG)"
        db.Execute "INSERT INTO T VALUES (1, 'one', 1)"
        db.Execute "INSERT INTO T VALUES (2, 'two', 2)"
        db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
        db.Close
        Exit Sub
    End If
    P = App.Path & "\"
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    f = FreeFile
    Open P & "inet.txt" For Input As #f
    For i = 0 To 6
        Line Input #f, a(i)
    Next
    Close #f
    Srv = a(0): Host = a(1): SyncId = a(2): SyncName = a(3): Drop = a(4): Scr = a(5): FsAddr = a(6)
    gF = FreeFile
    Open P & "expected\d_rep53n.txt" For Output As #gF
    S = Srv & "\s.mdb"
    Kill P & "c.mdb"
    Kill P & "c2.mdb"
    Err.Clear

    L "== 1 the set: the Design Master on the server (managed by its Synchronizer); a replica of it here"
    Set db = DBEngine.OpenDatabase(S)
    db.MakeReplica P & "c.mdb", "client"
    E "MakeReplica"
    db.Close
    Rows S, "server"
    Rows P & "c.mdb", "client"
    Info P & "c.mdb", "client"

    L "== 2 changes on both sides, DAO dbRepImpExpChanges + dbRepSyncInternet"
    Ex S, "UPDATE T SET Name = 'S-1' WHERE ID = 1"
    Ex P & "c.mdb", "INSERT INTO T (ID, Name, N) VALUES (3, 'C-3', 3)"
    DaoSync P & "c.mdb", Url("s.mdb"), dbRepImpExpChanges + dbRepSyncInternet, "sync 2"
    Rows S, "server"
    Rows P & "c.mdb", "client"
    Info S, "server"
    Info P & "c.mdb", "client"

    L "== 3 nothing to exchange"
    DaoSync P & "c.mdb", Url("s.mdb"), dbRepImpExpChanges + dbRepSyncInternet, "sync 3"
    Info P & "c.mdb", "client"

    L "== 4 a conflict (the same row on both sides)"
    Ex S, "UPDATE T SET Name = 'S-2', N = 20 WHERE ID = 2"
    Ex P & "c.mdb", "UPDATE T SET Name = 'C-2', N = 21 WHERE ID = 2"
    DaoSync P & "c.mdb", Url("s.mdb"), dbRepImpExpChanges + dbRepSyncInternet, "sync 4"
    Rows S, "server"
    Rows P & "c.mdb", "client"
    Info S, "server"
    Info P & "c.mdb", "client"

    L "== 5 a delete here, an insert there: JRO jrSyncModeInternet"
    Ex P & "c.mdb", "DELETE FROM T WHERE ID = 3"
    Ex S, "INSERT INTO T (ID, Name, N) VALUES (4, 'S-4', 4)"
    JroSync P & "c.mdb", Url("s.mdb"), 3, 3, "jro sync 5"
    Rows S, "server"
    Rows P & "c.mdb", "client"
    Info S, "server"

    L "== 6 export only, import only"
    Ex P & "c.mdb", "UPDATE T SET N = 100 WHERE ID = 1"
    Ex S, "UPDATE T SET N = 400 WHERE ID = 4"
    DaoSync P & "c.mdb", Url("s.mdb"), dbRepExportChanges + dbRepSyncInternet, "export 6"
    Rows S, "server"
    Rows P & "c.mdb", "client"
    DaoSync P & "c.mdb", Url("s.mdb"), dbRepImportChanges + dbRepSyncInternet, "import 6"
    Rows S, "server"
    Rows P & "c.mdb", "client"
    JroSync P & "c.mdb", Url("s.mdb"), 1, 3, "jro export 6"
    JroSync P & "c.mdb", Url("s.mdb"), 2, 3, "jro import 6"

    L "== 7 a replica of the replica: its first exchange with the server"
    Set db = DBEngine.OpenDatabase(P & "c.mdb")
    db.MakeReplica P & "c2.mdb", "client 2"
    E "MakeReplica c2"
    db.Close
    Ex P & "c2.mdb", "INSERT INTO T (ID, Name, N) VALUES (5, 'C2-5', 5)"
    Ex S, "UPDATE T SET Name = 'S-1b' WHERE ID = 1"
    DaoSync P & "c2.mdb", Url("s.mdb"), dbRepImpExpChanges + dbRepSyncInternet, "sync 7"
    Rows S, "server"
    Rows P & "c2.mdb", "client 2"
    Info S, "server"
    Info P & "c2.mdb", "client 2"

    L "== 8 errors"
    DaoSync P & "c.mdb", Url("nosuch.mdb"), dbRepImpExpChanges + dbRepSyncInternet, "no such replica"
    DaoSync P & "c.mdb", "http://" & Host & "/nodrop/s.mdb", dbRepImpExpChanges + dbRepSyncInternet, "another dropbox"
    DaoSync P & "c.mdb", "http://nosuchserver53/" & Drop & "/s.mdb", dbRepImpExpChanges + dbRepSyncInternet, "another server"
    DaoSync P & "c.mdb", Url("s.mdb"), dbRepImpExpChanges, "a URL without dbRepSyncInternet"
    DaoSync P & "c.mdb", P & "c2.mdb", dbRepImpExpChanges + dbRepSyncInternet, "a path with dbRepSyncInternet"
    DaoSync P & "c.mdb", "http://" & Host & "/" & Drop, dbRepImpExpChanges + dbRepSyncInternet, "no file"
    JroSync P & "c.mdb", Url("nosuch.mdb"), 3, 3, "jro no such replica"
    JroSync P & "c.mdb", P & "c2.mdb", 3, 3, "jro a path, jrSyncModeInternet"
    Rows P & "c.mdb", "client"
    L "== end"
    Close #gF
End Sub
