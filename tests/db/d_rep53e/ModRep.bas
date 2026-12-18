Attribute VB_Name = "ModRep"
Option Explicit
' d_rep53e (Phase 53 part 2): the replication of Jet 3.5 (DAO 3.51, dbVersion30): Replicable, the system tables and
' fields of Jet 3.5 (DAO 3.51 cannot read them: 3112), MakeReplica full / partial / read-only, Synchronize, conflicts by
' record (the version with more changes wins; the loser in the conflict table of the replica that began the exchange),
' design changes, PopulatePartial, dbRepSyncInternet without a Synchronizer. Expected: the output of VB6 (VB-TESTS/DEV-53
' p5t).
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
    For Each t In Array("MSysSchChange", "MSysSchemaProb", "MSysTableGuids", "MSysTombstone", "MSysConflicts", "MSysGenHistory", "MSysExchangeLog")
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

Private Sub AllTables(ByVal fn As String)
    Dim db As DAO.Database, td As DAO.TableDef, s As String
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    For Each td In db.TableDefs
        s = s & td.Name & "(" & Hex$(td.Attributes) & ") "
    Next
    L "  all tables " & fn & ": " & s
    L "  db props: Replicable=" & PV(db, "Replicable") & " ReplicableBool=" & PV(db, "ReplicableBool") & " ReplicaID=" & IIf(db.ReplicaID Like "{guid *", "guid", "[" & db.ReplicaID & "]") & " Version=" & db.Version
    db.Close
End Sub

Sub Main()
    Dim db As DAO.Database, dr As DAO.Database, f As Variant
    P = App.Path & "\"
    On Error Resume Next
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    For Each f In Array("m", "r", "pr", "ro")
        Kill P & f & ".mdb"
    Next
    Err.Clear
    gF = FreeFile
    Open P & "expected\d_rep53e.txt" For Output As #gF
    L "== 1 set (DBEngine " & DBEngine.Version & ")"
    Set db = DBEngine.CreateDatabase(P & "m.mdb", dbLangGeneral, dbVersion30)
    E "create"
    Ex db, "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30), N LONG, M MEMO)"
    Ex db, "INSERT INTO T VALUES (1, 'one', 1, 'm1')"
    Ex db, "INSERT INTO T VALUES (2, 'two', 2, 'm2')"
    Ex db, "INSERT INTO T VALUES (3, 'three', 3, 'm3')"
    db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
    E "Replicable"
    db.Close
    AllTables "m.mdb"
    Info "m.mdb", "T"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    db.MakeReplica P & "r.mdb", "R"
    E "MakeReplica"
    db.MakeReplica P & "pr.mdb", "Partial", dbRepMakePartial
    E "MakeReplica partial"
    db.MakeReplica P & "ro.mdb", "RO", dbRepMakeReadOnly
    E "MakeReplica ro"
    db.Close
    AllTables "r.mdb"
    Info "r.mdb", "T"
    L "== 2 changes, Synchronize"
    ExF "m.mdb", "UPDATE T SET Name = 'ONE' WHERE ID = 1"
    ExF "r.mdb", "UPDATE T SET N = 22 WHERE ID = 2"
    ExF "r.mdb", "DELETE FROM T WHERE ID = 3"
    ExF "r.mdb", "INSERT INTO T (ID, Name, N, M) VALUES (4, 'four', 4, 'm4')"
    ExF "ro.mdb", "UPDATE T SET N = 9 WHERE ID = 1"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "Synchronize"
    Info "m.mdb", "T"
    Info "r.mdb", "T"
    L "== 3 the same record, other fields (a conflict in Jet 3.5: the version of more changes wins)"
    ExF "m.mdb", "UPDATE T SET Name = 'M-two' WHERE ID = 2"
    ExF "r.mdb", "UPDATE T SET N = 221 WHERE ID = 2"
    ExF "r.mdb", "UPDATE T SET N = 222 WHERE ID = 2"
    ExF "m.mdb", "UPDATE T SET M = 'm1-m' WHERE ID = 1"
    ExF "r.mdb", "UPDATE T SET M = 'm1-r' WHERE ID = 1"
    ExF "r.mdb", "UPDATE T SET Name = 'ONE-R' WHERE ID = 1"
    ExF "m.mdb", "UPDATE T SET Name = 'FOUR-M' WHERE ID = 4"
    ExF "m.mdb", "UPDATE T SET N = 44 WHERE ID = 4"
    ExF "r.mdb", "UPDATE T SET M = 'm4-r' WHERE ID = 4"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "Synchronize conflict"
    Info "m.mdb", "T", "T_Conflict"
    Info "r.mdb", "T", "T_Conflict"
    L "== 4 design changes"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    Ex db, "ALTER TABLE T ADD COLUMN X TEXT(10)"
    Ex db, "UPDATE T SET X = 'x' & ID"
    Ex db, "CREATE INDEX ixN ON T (N)"
    Ex db, "CREATE TABLE T2 (K LONG CONSTRAINT PK2 PRIMARY KEY, S TEXT(20), Z MEMO)"
    Ex db, "INSERT INTO T2 VALUES (1, 's1', 'z1')"
    db.Close
    SetRep "m.mdb", "T2", "T"
    Info "m.mdb", "T", "T2"
    Sync "r.mdb", "m.mdb", dbRepImpExpChanges, "Synchronize design"
    Info "r.mdb", "T", "T2"
    L "== 5 partial, read-only, Internet"
    Set dr = DBEngine.OpenDatabase(P & "pr.mdb", True)
    dr.TableDefs("T").ReplicaFilter = "N > 1"
    E "ReplicaFilter"
    dr.PopulatePartial P & "m.mdb"
    E "PopulatePartial"
    dr.Close
    Info "pr.mdb", "T"
    Sync "m.mdb", "ro.mdb", dbRepImpExpChanges, "Synchronize ro"
    Info "ro.mdb", "T"
    Sync "r.mdb", "http://localhost/m.mdb", dbRepImpExpChanges Or dbRepSyncInternet, "Internet"
    L "== end"
    Close #gF
End Sub
