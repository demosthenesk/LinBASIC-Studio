Attribute VB_Name = "ModRep"
Option Explicit
' d_rep53 (Phase 53): the design changes of a Design Master reaching its replicas (tables, fields, indexes, a table
' made replicable or local later), a replica of a replica, PartialReplica of relations, dbRepSyncInternet without a
' Synchronizer. What does not change from run to run. Expected: the output of VB6 (VB-TESTS/DEV-53).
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

Private Sub Rows(db As DAO.Database, ByVal t As String)
    Dim rs As DAO.Recordset, s As String, i As Integer, f As DAO.Field
    On Error Resume Next
    Set rs = db.OpenRecordset("SELECT * FROM [" & t & "]", dbOpenSnapshot)
    If Err.Number <> 0 Then E "rows " & t: Exit Sub
    s = "  " & t & ":"
    Do While Not rs.EOF
        s = s & " "
        i = 0
        For Each f In rs.Fields
            If Left$(f.Name, 2) <> "s_" Then
                If i > 0 Then s = s & "/"
                s = s & f.Value
                i = i + 1
            End If
        Next
        rs.MoveNext
    Loop
    L s
    rs.Close
End Sub

Private Sub Fields(db As DAO.Database, ByVal t As String)
    Dim td As DAO.TableDef, f As DAO.Field, ix As DAO.Index, s As String, j As Integer
    On Error Resume Next
    Set td = db.TableDefs(t)
    If Err.Number <> 0 Then E "td " & t: Exit Sub
    L "  table " & t & " attr=" & Hex$(td.Attributes) & " Replicable=" & PV(td, "Replicable") & " KeepLocal=" & PV(td, "KeepLocal") & " ConflictTable=" & PV(td, "ConflictTable")
    s = ""
    For Each f In td.Fields
        s = s & " " & f.Name & "(" & f.OrdinalPosition & "," & f.Type & "," & f.Size & "," & Hex$(f.Attributes) & IIf(f.DefaultValue <> "", "," & f.DefaultValue, "") & ")"
    Next
    L "   fields" & s
    s = ""
    For Each ix In td.Indexes
        s = s & " " & ix.Name & "("
        For j = 0 To ix.Fields.Count - 1
            s = s & IIf(j > 0, "+", "") & ix.Fields(j).Name
        Next
        s = s & IIf(ix.Primary, ",pk", "") & IIf(ix.Unique, ",u", "") & IIf(ix.Foreign, ",fk", "") & ")"
    Next
    L "   indexes" & s
    E "fields " & t
End Sub

Private Sub Tables(db As DAO.Database)
    Dim td As DAO.TableDef, s As String
    On Error Resume Next
    For Each td In db.TableDefs
        If Left$(td.Name, 4) <> "MSys" Then s = s & td.Name & "(" & Hex$(td.Attributes) & "," & PV(td, "Replicable") & ") "
    Next
    L "  tables: " & s
End Sub

Private Sub Rels(db As DAO.Database)
    Dim r As DAO.Relation, s As String
    On Error Resume Next
    For Each r In db.Relations
        s = s & " " & r.Name & "(" & r.Table & "->" & r.ForeignTable & "," & Hex$(r.Attributes) & ",PartialReplica=" & PV(r, "PartialReplica") & ")"
    Next
    L "  relations:" & s
End Sub

Private Sub SysCount(db As DAO.Database)
    Dim rs As DAO.Recordset, t As Variant, s As String
    On Error Resume Next
    For Each t In Array("MSysSchChange", "MSysSchemaProb", "MSysTableGuids", "MSysTombstone", "MSysConflicts")
        Set rs = db.OpenRecordset("SELECT COUNT(*) AS C FROM [" & t & "]", dbOpenSnapshot)
        If Err.Number <> 0 Then
            s = s & " " & t & "=<err " & Err.Number & ">"
            Err.Clear
        Else
            s = s & " " & t & "=" & rs!C
            rs.Close
        End If
    Next
    L "  sys:" & s
End Sub

Private Sub Info(ByVal fn As String, ParamArray tabs() As Variant)
    Dim db As DAO.Database, t As Variant
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    If Err.Number <> 0 Then E "open " & fn: Exit Sub
    L " " & fn & ": DesignMaster=" & IIf(db.ReplicaID = db.DesignMasterID, "self", "other")
    Tables db
    For Each t In tabs
        Fields db, CStr(t)
        Rows db, CStr(t)
    Next
    Rels db
    SysCount db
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
    db.Synchronize IIf(InStr(b, ":") > 0, b, P & b), t
    E lbl
    db.Close
End Sub

Private Sub SetRep(ByVal fn As String, ByVal t As String, ByVal v As String)
    Dim db As DAO.Database, td As DAO.TableDef
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn, True)
    Set td = db.TableDefs(t)
    td.Properties("Replicable") = v
    If Err.Number = 3270 Then
        Err.Clear
        td.Properties.Append td.CreateProperty("Replicable", dbText, v)
    End If
    E "Replicable " & t & "=" & v
    db.Close
End Sub

Sub Main()
    Dim db As DAO.Database, dr As DAO.Database, td As DAO.TableDef, f As Variant, rel As DAO.Relation
    P = App.Path & "\"
    On Error Resume Next
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    For Each f In Array("m", "r", "r2", "x", "m2", "pr", "fr", "m3", "r3")
        Kill P & f & ".mdb"
    Next
    Err.Clear
    gF = FreeFile
    Open P & "expected\d_rep53.txt" For Output As #gF

    L "== 1 set"
    Set db = DBEngine.CreateDatabase(P & "m.mdb", dbLangGeneral, dbVersion40)
    Ex db, "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30), N LONG, Old TEXT(10))"
    Ex db, "CREATE TABLE D (K LONG CONSTRAINT PKD PRIMARY KEY, V TEXT(10))"
    Ex db, "INSERT INTO T VALUES (1, 'one', 1, 'o1')"
    Ex db, "INSERT INTO T VALUES (2, 'two', 2, 'o2')"
    Ex db, "INSERT INTO D VALUES (1, 'd1')"
    db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
    E "Replicable"
    db.MakeReplica P & "r.mdb", "R"
    E "MakeReplica r"
    db.Close
    Info "r.mdb", "T"

    L "== 2 design changes in the Design Master"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    Ex db, "CREATE TABLE T2 (K LONG CONSTRAINT PK2 PRIMARY KEY, S TEXT(20))"
    Ex db, "INSERT INTO T2 VALUES (1, 'local')"
    Ex db, "CREATE TABLE T3 (K LONG CONSTRAINT PK3 PRIMARY KEY, S TEXT(20), M MEMO)"
    Ex db, "INSERT INTO T3 VALUES (1, 'three', 'memo')"
    Ex db, "ALTER TABLE T ADD COLUMN X TEXT(10)"
    Ex db, "UPDATE T SET X = 'x' & ID"
    Ex db, "CREATE INDEX ixN ON T (N)"
    Ex db, "CREATE UNIQUE INDEX ixNameN ON T (Name, N)"
    Ex db, "ALTER TABLE T DROP COLUMN Old"
    Ex db, "DROP TABLE D"
    db.Close
    SetRep "m.mdb", "T3", "T"
    Info "m.mdb", "T", "T2", "T3"
    Info "r.mdb", "T"

    L "== 3 Synchronize m <-> r"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "Synchronize"
    Info "m.mdb", "T", "T3"
    Info "r.mdb", "T", "T2", "T3", "D"

    L "== 4 more: from the replica's side (import), a field changed, an index dropped, a table made replicable later"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    Ex db, "ALTER TABLE T ALTER COLUMN X TEXT(40)"
    Ex db, "DROP INDEX ixN ON T"
    Ex db, "ALTER TABLE T3 ADD COLUMN Q LONG"
    Ex db, "UPDATE T3 SET Q = 7"
    Ex db, "INSERT INTO T (ID, Name, N, X) VALUES (3, 'three', 3, 'x3')"
    db.Close
    SetRep "m.mdb", "T2", "T"
    ExF "r.mdb", "UPDATE T SET Name = 'ONE' WHERE ID = 1"
    ExF "r.mdb", "ALTER TABLE T ADD COLUMN W LONG"
    Sync "r.mdb", "m.mdb", dbRepImpExpChanges, "Synchronize from r"
    Info "r.mdb", "T", "T2", "T3"
    Info "m.mdb", "T"

    L "== 5 a replica of a replica, then a change reaches it through r"
    Set dr = DBEngine.OpenDatabase(P & "r.mdb")
    dr.MakeReplica P & "r2.mdb", "R2"
    E "MakeReplica r2"
    dr.Close
    ExF "m.mdb", "CREATE TABLE T4 (K LONG CONSTRAINT PK4 PRIMARY KEY)"
    SetRep "m.mdb", "T4", "T"
    ExF "m.mdb", "INSERT INTO T4 (K) VALUES (44)"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "Synchronize m r"
    Sync "r.mdb", "r2.mdb", dbRepImpExpChanges, "Synchronize r r2"
    Info "r2.mdb", "T", "T4"

    L "== 6 Replicable = F of a table in the Design Master; export only"
    SetRep "m.mdb", "T4", "F"
    ExF "m.mdb", "ALTER TABLE T3 DROP COLUMN Q"
    Sync "m.mdb", "r.mdb", dbRepExportChanges, "Synchronize export"
    Info "m.mdb", "T4"
    Info "r.mdb", "T3", "T4"

    L "== 7 PartialReplica of a relation"
    Set db = DBEngine.CreateDatabase(P & "m2.mdb", dbLangGeneral, dbVersion40)
    Ex db, "CREATE TABLE P (ID LONG CONSTRAINT PKP PRIMARY KEY, Region TEXT(5))"
    Ex db, "CREATE TABLE C (ID LONG CONSTRAINT PKC PRIMARY KEY, PID LONG, V TEXT(10))"
    Ex db, "CREATE TABLE G (ID LONG CONSTRAINT PKG PRIMARY KEY, CID LONG)"
    Ex db, "ALTER TABLE C ADD CONSTRAINT PC FOREIGN KEY (PID) REFERENCES P (ID)"
    Ex db, "ALTER TABLE G ADD CONSTRAINT CG FOREIGN KEY (CID) REFERENCES C (ID)"
    Ex db, "INSERT INTO P VALUES (1, 'N')"
    Ex db, "INSERT INTO P VALUES (2, 'S')"
    Ex db, "INSERT INTO P VALUES (3, 'N')"
    Ex db, "INSERT INTO C (ID, PID, V) VALUES (10, 1, 'c1n')"
    Ex db, "INSERT INTO C (ID, PID, V) VALUES (20, 2, 'c2s')"
    Ex db, "INSERT INTO C (ID, PID, V) VALUES (30, 3, 'c3n')"
    Ex db, "INSERT INTO C (ID, PID, V) VALUES (31, 3, 'c3n2')"
    Ex db, "INSERT INTO G VALUES (100, 10)"
    Ex db, "INSERT INTO G VALUES (200, 20)"
    db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
    E "Replicable m2"
    Rels db
    Set rel = db.Relations("PC")
    L "  full PartialReplica=" & PV(rel, "PartialReplica")
    rel.PartialReplica = True
    E "PartialReplica in a full replica"
    db.MakeReplica P & "pr.mdb", "Partial", dbRepMakePartial
    E "MakeReplica partial"
    db.Close
    Info "pr.mdb", "P", "C", "G"
    Set dr = DBEngine.OpenDatabase(P & "pr.mdb", True)
    E "open pr"
    L "  partial PartialReplica PC=" & dr.Relations("PC").PartialReplica
    E "read PartialReplica"
    dr.TableDefs("P").ReplicaFilter = "Region = 'N'"
    E "ReplicaFilter P"
    dr.Relations("PC").PartialReplica = True
    E "PartialReplica PC"
    dr.Relations("CG").PartialReplica = True
    E "PartialReplica CG"
    L "  PartialReplica PC=" & dr.Relations("PC").PartialReplica & " CG=" & dr.Relations("CG").PartialReplica
    dr.PopulatePartial P & "m2.mdb"
    E "PopulatePartial"
    dr.Close
    Info "pr.mdb", "P", "C", "G"
    ExF "m2.mdb", "INSERT INTO C (ID, PID, V) VALUES (11, 1, 'c1n-b')"
    ExF "m2.mdb", "INSERT INTO C (ID, PID, V) VALUES (21, 2, 'c2s-b')"
    ExF "m2.mdb", "INSERT INTO G (ID, CID) VALUES (101, 11)"
    ExF "m2.mdb", "UPDATE P SET Region = 'N' WHERE ID = 2"
    ExF "pr.mdb", "INSERT INTO C (ID, PID, V) VALUES (12, 1, 'c1n-pr')"
    ExF "pr.mdb", "INSERT INTO C (ID, PID, V) VALUES (22, 2, 'c2-pr')"
    Sync "pr.mdb", "m2.mdb", dbRepImpExpChanges, "Synchronize partial"
    Info "pr.mdb", "P", "C", "G"
    Info "m2.mdb", "C"
    Set dr = DBEngine.OpenDatabase(P & "pr.mdb", True)
    dr.Relations("PC").PartialReplica = False
    E "PartialReplica False"
    dr.TableDefs("C").ReplicaFilter = "V Like 'c1*'"
    E "ReplicaFilter C"
    dr.PopulatePartial P & "m2.mdb"
    E "PopulatePartial 2"
    dr.Close
    Info "pr.mdb", "P", "C", "G"

    L "== 8 dbRepSyncInternet without a Synchronizer"
    Sync "r.mdb", "m.mdb", dbRepImpExpChanges Or dbRepSyncInternet, "Internet path"
    Sync "r.mdb", "http://localhost/m.mdb", dbRepImpExpChanges Or dbRepSyncInternet, "Internet http"
    Sync "r.mdb", "http://localhost/m.mdb", dbRepImpExpChanges, "http direct"
    Sync "r.mdb", "ftp://localhost/m.mdb", dbRepImpExpChanges Or dbRepSyncInternet, "Internet ftp"
    Sync "r.mdb", "http://nohost.invalid/m.mdb", dbRepImportChanges Or dbRepSyncInternet, "Internet import"
    Sync "r.mdb", "http://localhost/m.mdb", dbRepSyncInternet, "Internet only"
    L "== end"
    Close #gF
End Sub
