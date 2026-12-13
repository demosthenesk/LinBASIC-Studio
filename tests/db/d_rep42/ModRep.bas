Attribute VB_Name = "ModRep"
Option Explicit
' d_rep42 (Phase 42): the replication of Jet with DAO 3.6 - Replicable, MakeReplica (full, partial, read-only),
' ReplicaID / DesignMasterID, Synchronize (both ways, export, import), conflicts (T_Conflict, MSysConflicts),
' ReplicaFilter / PopulatePartial, a read-only replica, a new Design Master; what does not change from run to run
' (no GUIDs, nicknames or dates). Expected: the output of VB6 (VB-TESTS/DEV-42).
Private gF As Integer
Private P As String

Private Sub L(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then L "  err " & lbl & ": " & Err.Number & " [" & Replace(Err.Description, P, "<path>") & "]"
    Err.Clear
End Sub

Private Function PV(o As Object, ByVal nm As String) As String
    On Error Resume Next
    Dim s As String
    s = CStr(o.Properties(nm).Value)
    If Err.Number <> 0 Then s = "<err " & Err.Number & ">"
    PV = s
End Function

Private Function IsGuid(ByVal s As String) As String
    IsGuid = IIf(s Like "{guid {????????-????-????-????-????????????}}", "guid", "[" & s & "]")
End Function

Private Sub Rows(db As DAO.Database, ByVal t As String)
    Dim rs As DAO.Recordset, s As String
    On Error Resume Next
    Set rs = db.OpenRecordset("SELECT ID, Name, N FROM [" & t & "] ORDER BY ID, Name", dbOpenSnapshot)
    If Err.Number <> 0 Then E "rows " & t: Exit Sub
    s = "  " & t & ":"
    Do While Not rs.EOF
        s = s & " " & rs!ID & "/" & rs!Name & "/" & rs!N
        rs.MoveNext
    Loop
    L s
    rs.Close
End Sub

Private Sub Fields(db As DAO.Database, ByVal t As String)
    Dim td As DAO.TableDef, f As DAO.Field, ix As DAO.Index, s As String
    On Error Resume Next
    Set td = db.TableDefs(t)
    If Err.Number <> 0 Then E "td " & t: Exit Sub
    L "  table " & t & " attr=" & Hex$(td.Attributes) & " Replicable=" & PV(td, "Replicable") & " KeepLocal=" & PV(td, "KeepLocal") _
      & " ReplicaFilter=" & PV(td, "ReplicaFilter") & " ConflictTable=" & PV(td, "ConflictTable")
    s = ""
    For Each f In td.Fields
        s = s & " " & f.Name & "(" & f.OrdinalPosition & "," & f.Type & "," & Hex$(f.Attributes) & IIf(f.DefaultValue <> "", "," & f.DefaultValue, "") & ")"
    Next
    L "   fields" & s
    s = ""
    For Each ix In td.Indexes
        s = s & " " & ix.Name & "(" & ix.Fields(0).Name & IIf(ix.Primary, ",pk", "") & IIf(ix.Unique, ",u", "") & ")"
    Next
    L "   indexes" & s
    E "fields " & t
End Sub

Private Sub Tables(db As DAO.Database)
    Dim td As DAO.TableDef, s As String
    On Error Resume Next
    For Each td In db.TableDefs
        s = s & td.Name & "(" & Hex$(td.Attributes) & ") "
    Next
    L "  tables: " & s
End Sub

Private Sub Sys(db As DAO.Database)
    Dim rs As DAO.Recordset, s As String
    On Error Resume Next
    Set rs = db.OpenRecordset("SELECT Description, Priority, ReadOnly, Attributes FROM MSysReplicas ORDER BY Description", dbOpenSnapshot)
    s = "  replicas:"
    Do While Not rs.EOF
        s = s & " " & rs!Description & "/" & rs!Priority & "/" & rs!ReadOnly & "/" & rs!Attributes
        rs.MoveNext
    Loop
    L s
    E "MSysReplicas"
    Set rs = db.OpenRecordset("SELECT ConflictDescCode, Reason FROM MSysConflicts ORDER BY ConflictDescCode", dbOpenSnapshot)
    Do While Not rs.EOF
        L "  conflict " & rs!ConflictDescCode & " " & rs!Reason
        rs.MoveNext
    Loop
    E "MSysConflicts"
    Set rs = db.OpenRecordset("SELECT Reason, ConflictDescCode FROM MSysTombstone ORDER BY Reason", dbOpenSnapshot)
    s = "  tombstones:"
    Do While Not rs.EOF
        s = s & " " & rs!Reason & "/" & rs!ConflictDescCode
        rs.MoveNext
    Loop
    L s
    E "MSysTombstone"
    Set rs = db.OpenRecordset("SELECT TableName, Leaf FROM MSysTableGuids ORDER BY TableName", dbOpenSnapshot)
    s = "  tableguids:"
    Do While Not rs.EOF
        s = s & " " & rs!TableName & "/" & rs!Leaf
        rs.MoveNext
    Loop
    L s
    E "MSysTableGuids"
End Sub

Private Sub Info(ByVal fn As String, Optional ByVal full As Boolean = False)
    Dim db As DAO.Database, id As String, dm As String
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    If Err.Number <> 0 Then E "open " & fn: Exit Sub
    id = db.ReplicaID: dm = db.DesignMasterID
    L " " & fn & ": Replicable=" & PV(db, "Replicable") & " ReplicableBool=" & PV(db, "ReplicableBool") & " ReplicaID=" & IsGuid(id) _
      & " DesignMaster=" & IIf(id = dm, "self", IsGuid(dm)) & " Updatable=" & db.Updatable
    E "ids " & fn
    Rows db, "T"
    If full Then
        Tables db
        Fields db, "T"
        Rows db, "T_Conflict"
        Sys db
    End If
    db.Close
End Sub

Private Sub Ex(db As DAO.Database, ByVal sql As String)
    On Error Resume Next
    db.Execute sql, dbFailOnError
    E sql
End Sub

Private Sub ExF(ByVal fn As String, ByVal sql As String)
    Dim db As DAO.Database
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    E "open " & fn
    Ex db, sql
    db.Close
End Sub

Private Sub Sync(ByVal a As String, ByVal b As String, ByVal t As Long, ByVal lbl As String)
    Dim db As DAO.Database
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & a)
    db.Synchronize P & b, t
    E lbl
    db.Close
End Sub

Sub Main()
    Dim db As DAO.Database, dr As DAO.Database, td As DAO.TableDef, f As Variant
    P = App.Path & "\"
    On Error Resume Next
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    For Each f In Array("m", "r", "p", "ro", "x")
        Kill P & f & ".mdb"
    Next
    Err.Clear
    gF = FreeFile
    Open P & "expected\d_rep42.txt" For Output As #gF

    L "== 1 create"
    Set db = DBEngine.CreateDatabase(P & "m.mdb", dbLangGeneral, dbVersion40)
    E "create"
    Ex db, "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30), N LONG)"
    Ex db, "CREATE TABLE L (K TEXT(10), Q LONG)"
    Ex db, "INSERT INTO T VALUES (1, 'one', 1)"
    Ex db, "INSERT INTO T VALUES (2, 'two', 2)"
    Ex db, "INSERT INTO T VALUES (3, 'three', 3)"
    Ex db, "INSERT INTO L VALUES ('a', 1)"
    db.Close
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    L "  ReplicaID=[" & db.ReplicaID & "] DesignMasterID=[" & db.DesignMasterID & "] Replicable=" & PV(db, "Replicable")
    L "  T ConflictTable=[" & db.TableDefs("T").ConflictTable & "] ReplicaFilter=" & PV(db.TableDefs("T"), "ReplicaFilter")
    E "ids0"
    db.MakeReplica P & "x.mdb", "x"
    E "MakeReplica0"
    db.Synchronize P & "x.mdb"
    E "Synchronize0"
    db.Close

    L "== 2 Replicable"
    Set db = DBEngine.OpenDatabase(P & "m.mdb", True)
    Set td = db.TableDefs("L")
    td.Properties.Append td.CreateProperty("KeepLocal", dbText, "T")
    E "KeepLocal"
    db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
    E "Replicable"
    db.Close
    Info "m.mdb", True
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    Fields db, "L"
    Ex db, "INSERT INTO T VALUES (9, 'nine', 9)"
    db.Close

    L "== 3 MakeReplica"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    db.MakeReplica P & "r.mdb", "Replica of m"
    E "MakeReplica"
    db.MakeReplica P & "p.mdb", "Partial", dbRepMakePartial
    E "MakeReplica partial"
    db.MakeReplica P & "ro.mdb", "ReadOnly", dbRepMakeReadOnly
    E "MakeReplica ro"
    db.MakeReplica P & "r.mdb", "again"
    E "MakeReplica exists"
    db.Close
    Info "m.mdb", True
    Info "r.mdb", True
    Info "p.mdb", True
    Info "ro.mdb"

    L "== 4 changes"
    ExF "m.mdb", "UPDATE T SET Name = 'ONE' WHERE ID = 1"
    ExF "m.mdb", "INSERT INTO T (ID, Name, N) VALUES (4, 'four', 4)"
    Set dr = DBEngine.OpenDatabase(P & "r.mdb")
    Ex dr, "UPDATE T SET N = 22 WHERE ID = 2"
    Ex dr, "DELETE FROM T WHERE ID = 3"
    Ex dr, "INSERT INTO T (ID, Name, N) VALUES (5, 'five', 5)"
    Ex dr, "CREATE TABLE Z (A LONG)"
    Ex dr, "ALTER TABLE T ADD COLUMN W LONG"
    Ex dr, "DROP TABLE Z"
    dr.Close
    ExF "ro.mdb", "UPDATE T SET N = 9 WHERE ID = 1"
    Info "m.mdb"
    Info "r.mdb"

    L "== 5 Synchronize both"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "Synchronize"
    Info "m.mdb", True
    Info "r.mdb", True

    L "== 6 export only / import only"
    ExF "m.mdb", "UPDATE T SET N = 100 WHERE ID = 4"
    ExF "r.mdb", "UPDATE T SET N = 200 WHERE ID = 5"
    Sync "m.mdb", "r.mdb", dbRepExportChanges, "Synchronize export"
    Info "m.mdb"
    Info "r.mdb"
    Sync "m.mdb", "r.mdb", dbRepImportChanges, "Synchronize import"
    Info "m.mdb"
    Info "r.mdb"

    L "== 7 conflicts"
    ExF "m.mdb", "UPDATE T SET Name = 'M-one' WHERE ID = 1"
    ExF "r.mdb", "UPDATE T SET Name = 'R-one' WHERE ID = 1"
    ExF "m.mdb", "INSERT INTO T (ID, Name, N) VALUES (6, 'six-m', 6)"
    ExF "r.mdb", "INSERT INTO T (ID, Name, N) VALUES (6, 'six-r', 6)"
    ExF "m.mdb", "UPDATE T SET N = 444 WHERE ID = 4"
    ExF "r.mdb", "UPDATE T SET Name = 'R-four' WHERE ID = 4"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "Synchronize conflict"
    Info "m.mdb", True
    Info "r.mdb", True

    L "== 8 partial"
    Set dr = DBEngine.OpenDatabase(P & "p.mdb", True)
    E "open p"
    dr.TableDefs("T").ReplicaFilter = "N > 2"
    E "ReplicaFilter"
    L "  ReplicaFilter=" & dr.TableDefs("T").ReplicaFilter
    dr.PopulatePartial P & "m.mdb"
    E "PopulatePartial"
    dr.Close
    Info "p.mdb", True
    ExF "p.mdb", "INSERT INTO T (ID, Name, N) VALUES (7, 'seven', 1)"
    ExF "p.mdb", "UPDATE T SET Name = 'four-p' WHERE ID = 4"
    ExF "m.mdb", "UPDATE T SET Name = 'five-m' WHERE ID = 5"
    Sync "p.mdb", "m.mdb", dbRepImpExpChanges, "Synchronize partial"
    Info "p.mdb"
    Info "m.mdb"

    L "== 9 read-only replica"
    Sync "m.mdb", "ro.mdb", dbRepImpExpChanges, "Synchronize ro"
    Info "ro.mdb", True

    L "== 10 design master"
    Set dr = DBEngine.OpenDatabase(P & "r.mdb", True)
    dr.DesignMasterID = dr.ReplicaID
    E "DesignMasterID"
    dr.Close
    Info "r.mdb"
    Sync "r.mdb", "m.mdb", dbRepImpExpChanges, "Synchronize dm"
    Sync "r.mdb", "r.mdb", dbRepImpExpChanges, "Synchronize self"
    Sync "r.mdb", "nothere.mdb", dbRepImpExpChanges, "Synchronize missing"
    L "== end"
    Close #gF
End Sub
