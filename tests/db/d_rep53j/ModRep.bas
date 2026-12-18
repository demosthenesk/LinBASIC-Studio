Attribute VB_Name = "ModRep"
Option Explicit
' d_rep53j (Phase 53 part 2): JRO - Jet and Replication Objects 2.6 (JRO.Replica, Filters, Filter, JRO.JetEngine) as VB6
' sees them: ActiveConnection, the properties of a replica, MakeReplicable, CreateReplica (types, visibility, priority,
' read-only), Get/SetObjectReplicability, Filters and PopulatePartial, Synchronize direct, ConflictTables,
' DesignMasterId, JetEngine.CompactDatabase / RefreshCache, the errors. Expected: the output of VB6 (VB-TESTS/DEV-53/p8).
Private gF As Integer
Private P As String

Private Sub L(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then L "  err " & lbl & ": " & Err.Number & " [" & Replace(Replace(Err.Description, P, "<path>"), vbCrLf, " ") & "] " & Err.Source
    Err.Clear
End Sub

Private Function Cn(ByVal fn As String) As String
    Cn = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & P & fn
End Function

Private Function Gd(ByVal v As Variant) As String
    ' a GUID: its form only (the value changes from run to run)
    If IsNull(v) Then Gd = "Null": Exit Function
    If IsEmpty(v) Then Gd = "Empty": Exit Function
    Dim s As String
    s = CStr(v)
    If s Like "{????????-????-????-????-????????????}" Then Gd = "guid(" & TypeName(v) & ")" Else Gd = "[" & s & "](" & TypeName(v) & ")"
End Function

Private Sub Props(r As JRO.Replica, ByVal lbl As String)
    Dim s As String
    On Error Resume Next
    s = "  " & lbl & ":"
    s = s & " ReplicaType=" & r.ReplicaType
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " ReplicaId=" & Gd(r.ReplicaId)
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " DesignMasterId=" & Gd(r.DesignMasterId)
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " DM=" & IIf(CStr(r.DesignMasterId) = CStr(r.ReplicaId), "self", "other")
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " Priority=" & r.Priority
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " Retention=" & r.RetentionPeriod
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " Visibility=" & r.Visibility
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " ConflictFunction=[" & r.ConflictFunction & "]"
    If Err.Number Then s = s & "<err " & Err.Number & ">": Err.Clear
    L s
End Sub

Private Sub Rows(ByVal fn As String, ByVal t As String)
    Dim db As DAO.Database, rs As DAO.Recordset, s As String, i As Integer, f As DAO.Field
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    If Err.Number <> 0 Then E "open " & fn: Exit Sub
    Set rs = db.OpenRecordset("SELECT * FROM [" & t & "]", dbOpenSnapshot)
    If Err.Number <> 0 Then E "rows " & fn & " " & t: db.Close: Exit Sub
    s = "  " & fn & " " & t & ":"
    Do While Not rs.EOF
        s = s & " "
        i = 0
        For Each f In rs.Fields
            If Left$(f.Name, 2) <> "s_" And Left$(f.Name, 4) <> "Gen_" And f.Name <> "ConflictRowGuid" Then
                If i > 0 Then s = s & "/"
                s = s & f.Value
                i = i + 1
            End If
        Next
        rs.MoveNext
    Loop
    L s
    rs.Close
    db.Close
End Sub

Private Sub Struct(ByVal fn As String, ByVal t As String)
    Dim db As DAO.Database, td As DAO.TableDef, f As DAO.Field, s As String
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    If Err.Number <> 0 Then E "open " & fn: Exit Sub
    Set td = db.TableDefs(t)
    If Err.Number <> 0 Then E "td " & fn & " " & t: db.Close: Exit Sub
    For Each f In td.Fields
        s = s & " " & f.Name
    Next
    s = "  " & fn & " " & t & " fields:" & s
    s = s & " Replicable=" & td.Properties("Replicable").Value
    If Err.Number <> 0 Then s = s & "<err " & Err.Number & ">": Err.Clear
    s = s & " KeepLocal=" & td.Properties("KeepLocal").Value
    If Err.Number <> 0 Then s = s & "<err " & Err.Number & ">": Err.Clear
    L s
    db.Close
End Sub

Private Sub Ex(ByVal fn As String, ByVal sql As String)
    Dim db As DAO.Database
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    E "open " & fn
    db.Execute sql, dbFailOnError
    E fn & ": " & sql
    db.Close
End Sub

Private Sub Filt(r As JRO.Replica, ByVal lbl As String)
    Dim f As JRO.Filter, s As String, i As Long
    On Error Resume Next
    s = "  filters " & lbl & ": Count=" & r.Filters.Count
    If Err.Number <> 0 Then L s & "<err " & Err.Number & " [" & Err.Description & "] " & Err.Source & ">": Err.Clear: Exit Sub
    For i = 0 To r.Filters.Count - 1
        Set f = r.Filters(i)
        s = s & " (" & f.TableName & "," & f.FilterType & ",[" & f.FilterCriteria & "])"
    Next
    E "filters items"
    For Each f In r.Filters
        i = i + 1
    Next
    E "filters each"
    L s
End Sub

Sub Main()
    Dim r As JRO.Replica, r2 As JRO.Replica, r3 As JRO.Replica, o As Object, db As DAO.Database
    Dim rs As ADODB.Recordset, cn1 As ADODB.Connection, je As JRO.JetEngine, f As Variant, b As Boolean, s As String
    P = App.Path & "\"
    On Error Resume Next
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    For Each f In Array("m", "m2", "m3", "m4", "r4", "r", "pr", "lr", "ar", "ro", "p9", "mc", "mc2", "pl", "plc", "pl0", "x")
        Kill P & f & ".mdb"
    Next
    Err.Clear
    gF = FreeFile
    Open P & "expected\d_rep53j.txt" For Output As #gF

    L "== 1 a Replica before and after ActiveConnection"
    Set db = DBEngine.CreateDatabase(P & "m.mdb", dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30), N LONG)"
    db.Execute "CREATE TABLE L (K LONG CONSTRAINT PKL PRIMARY KEY, S TEXT(10))"
    db.Execute "CREATE TABLE P (ID LONG CONSTRAINT PKP PRIMARY KEY, Region TEXT(5))"
    db.Execute "CREATE TABLE C (ID LONG CONSTRAINT PKC PRIMARY KEY, PID LONG, V TEXT(10))"
    db.Execute "ALTER TABLE C ADD CONSTRAINT PC FOREIGN KEY (PID) REFERENCES P (ID)"
    db.CreateQueryDef "Q", "SELECT ID, Name FROM T"
    db.Execute "INSERT INTO T VALUES (1, 'one', 1)"
    db.Execute "INSERT INTO T VALUES (2, 'two', 2)"
    db.Execute "INSERT INTO T VALUES (3, 'three', 3)"
    db.Execute "INSERT INTO L VALUES (1, 'l1')"
    db.Execute "INSERT INTO P VALUES (1, 'N')"
    db.Execute "INSERT INTO P VALUES (2, 'S')"
    db.Execute "INSERT INTO C VALUES (10, 1, 'c1')"
    db.Execute "INSERT INTO C VALUES (20, 2, 'c2')"
    db.Close
    E "create m"
    Set db = DBEngine.CreateDatabase(P & "pl0.mdb", dbLangGeneral, dbVersion40)
    db.Close
    Set r = New JRO.Replica
    L "  TypeName=" & TypeName(r)
    Props r, "no connection"
    L "  ActiveConnection Is Nothing=" & (r.ActiveConnection Is Nothing)
    E "ActiveConnection get"
    b = r.GetObjectReplicability("T", "Tables")
    E "GetObjectReplicability without a connection"
    r.ActiveConnection = Cn("m.mdb")
    E "ActiveConnection let"
    L "  ActiveConnection: " & TypeName(r.ActiveConnection) & " State=" & r.ActiveConnection.State & " Provider=" & Left$(r.ActiveConnection.Provider, 23)
    E "ActiveConnection read"
    Props r, "not replicable"
    Filt r, "not replicable"
    L "  GetObjectReplicability T=" & r.GetObjectReplicability("T", "Tables") & " L=" & r.GetObjectReplicability("L", "Tables") & " Q=" & r.GetObjectReplicability("Q", "Queries")
    E "GetObjectReplicability"
    r.SetObjectReplicability "L", "Tables", False
    E "SetObjectReplicability L False"
    L "  after Set: L=" & r.GetObjectReplicability("L", "Tables")
    E "GetObjectReplicability L"
    r.GetObjectReplicability "Nope", "Tables"
    E "GetObjectReplicability Nope"
    r.GetObjectReplicability "T", "Bogus"
    E "GetObjectReplicability T Bogus"
    r.CreateReplica P & "r.mdb", "R"
    E "CreateReplica before MakeReplicable"
    r.Synchronize P & "m.mdb"
    E "Synchronize before MakeReplicable"

    L "== 2 MakeReplicable"
    r.MakeReplicable
    E "MakeReplicable with an open connection"
    Set r = Nothing
    Set r = New JRO.Replica
    r.MakeReplicable Cn("m.mdb")
    E "MakeReplicable"
    Props r, "after MakeReplicable"
    L "  ActiveConnection after: " & TypeName(r.ActiveConnection)
    E "ActiveConnection after"
    L "  GetObjectReplicability T=" & r.GetObjectReplicability("T", "Tables") & " L=" & r.GetObjectReplicability("L", "Tables") & " Q=" & r.GetObjectReplicability("Q", "Queries")
    E "GetObjectReplicability 2"
    r.MakeReplicable Cn("m.mdb")
    E "MakeReplicable again"
    Set r = Nothing
    Struct "m.mdb", "T"
    Struct "m.mdb", "L"
    Set r = New JRO.Replica
    r.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Mode=Share Exclusive;Data Source=" & P & "m.mdb"
    E "exclusive m"
    r.RetentionPeriod = 60
    E "RetentionPeriod = 60"
    r.RetentionPeriod = 2
    E "RetentionPeriod = 2"
    Props r, "retention"
    L "  ConflictFunction=[" & r.ConflictFunction & "]"
    E "ConflictFunction get"
    r.ConflictFunction = "MyResolver"
    E "ConflictFunction"
    Props r, "conflict function"
    r.ConflictFunction = ""
    E "ConflictFunction empty"
    r.SetObjectReplicability "L", "Tables", True
    E "SetObjectReplicability L True"
    L "  L=" & r.GetObjectReplicability("L", "Tables")
    r.ActiveConnection.Execute "CREATE TABLE N1 (K LONG CONSTRAINT PKN PRIMARY KEY)"
    E "create N1"
    L "  N1=" & r.GetObjectReplicability("N1", "Tables")
    E "N1"
    Set r = Nothing
    Struct "m.mdb", "L"
    Struct "m.mdb", "N1"

    Set db = DBEngine.CreateDatabase(P & "m2.mdb", dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30), N LONG)"
    db.Execute "INSERT INTO T VALUES (1, 'one', 1)"
    db.Close
    Set r = New JRO.Replica
    r.MakeReplicable Cn("m2.mdb"), False
    E "MakeReplicable column tracking False"
    Props r, "m2"
    Set r = Nothing
    Struct "m2.mdb", "T"

    L "== 3 CreateReplica"
    Set r = New JRO.Replica
    r.ActiveConnection = Cn("m.mdb")
    r.CreateReplica P & "r.mdb", "R"
    E "CreateReplica r"
    r.CreateReplica P & "pr.mdb", "PR", jrRepTypePartial
    E "CreateReplica pr"
    r.CreateReplica P & "lr.mdb", "LR", jrRepTypeFull, jrRepVisibilityLocal
    E "CreateReplica lr"
    r.CreateReplica P & "ar.mdb", "AR", jrRepTypeFull, jrRepVisibilityAnon, 50
    E "CreateReplica ar"
    r.CreateReplica P & "ro.mdb", "RO", jrRepTypeFull, jrRepVisibilityGlobal, 70, jrRepUpdReadOnly
    E "CreateReplica ro"
    r.CreateReplica P & "r.mdb", "R again"
    E "CreateReplica existing"
    r.CreateReplica P & "x.mdb", "DM", jrRepTypeDesignMaster
    E "CreateReplica design master"
    r.CreateReplica P & "x.mdb", "NR", jrRepTypeNotReplicable
    E "CreateReplica not replicable"
    r.CreateReplica P & "x.mdb", "P200", jrRepTypeFull, jrRepVisibilityGlobal, 200
    E "CreateReplica priority 200"
    r.CreateReplica P & "x.mdb", "V3", jrRepTypeFull, 3
    E "CreateReplica visibility 3"
    Kill P & "x.mdb"
    Err.Clear
    For Each f In Array("r", "pr", "lr", "ar", "ro")
        Set r2 = New JRO.Replica
        r2.ActiveConnection = Cn(f & ".mdb")
        E "open " & f
        Props r2, CStr(f)
        Set r2 = Nothing
    Next
    Struct "ro.mdb", "T"
    Ex "ro.mdb", "UPDATE T SET N = 9 WHERE ID = 1"
    Set r2 = New JRO.Replica
    r2.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Mode=Share Exclusive;Data Source=" & P & "ar.mdb"
    L "  ar T=" & r2.GetObjectReplicability("T", "Tables")
    E "ar GetObjectReplicability"
    r2.SetObjectReplicability "T", "Tables", False
    E "SetObjectReplicability at a replica"
    r2.RetentionPeriod = 100
    E "RetentionPeriod at a replica"
    Set r2 = Nothing
    Set r2 = New JRO.Replica
    r2.ActiveConnection = Cn("lr.mdb")
    r2.CreateReplica P & "x.mdb", "from local"
    E "CreateReplica of a local replica"
    Set r2 = Nothing
    Set r2 = New JRO.Replica
    r2.ActiveConnection = Cn("ar.mdb")
    r2.CreateReplica P & "x.mdb", "from anonymous"
    E "CreateReplica of an anonymous replica"
    Set r2 = Nothing
    Kill P & "x.mdb"
    Err.Clear

    L "== 4 Filters, PopulatePartial"
    Set r3 = New JRO.Replica
    r3.ActiveConnection = Cn("pr.mdb")
    Filt r3, "partial new"
    r3.Filters.Append "T", jrFilterTypeTable, "ID > 1"
    E "Append T"
    Set r3 = Nothing
    Set r3 = New JRO.Replica
    r3.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Mode=Share Exclusive;Data Source=" & P & "pr.mdb"
    E "exclusive"
    r3.Filters.Append "T", jrFilterTypeTable, "ID > 1"
    E "Append T exclusive"
    r3.Filters.Append "P", jrFilterTypeTable, "Region = 'N'"
    E "Append P"
    r3.Filters.Append "C", jrFilterTypeRelationship, "PC"
    E "Append C PC"
    r3.Filters.Append "T", jrFilterTypeTable, "ID > 2"
    E "Append T twice"
    r3.Filters.Append "Nope", jrFilterTypeTable, "True"
    E "Append Nope"
    r3.Filters.Append "L", jrFilterTypeTable, "True"
    E "Append L"
    r3.Filters.Append "C", jrFilterTypeRelationship, "NoRel"
    E "Append C NoRel"
    r3.Filters.Append "C", 5, "x"
    E "Append type 5"
    Filt r3, "appended"
    L "  Filters(""T"").FilterCriteria=" & r3.Filters("T").FilterCriteria
    E "Filters(""T"")"
    L "  Filters(9)=" & r3.Filters(9).TableName
    E "Filters(9)"
    r3.Filters.Refresh
    E "Refresh"
    Filt r3, "refreshed"
    r3.PopulatePartial P & "m.mdb"
    E "PopulatePartial with an open connection"
    Set r3 = Nothing
    Set r3 = New JRO.Replica
    r3.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Mode=Share Exclusive;Data Source=" & P & "pr.mdb"
    r3.PopulatePartial P & "m.mdb"
    E "PopulatePartial"
    Set r3 = Nothing
    Rows "pr.mdb", "T"
    Rows "pr.mdb", "P"
    Rows "pr.mdb", "C"
    Set r3 = New JRO.Replica
    r3.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Mode=Share Exclusive;Data Source=" & P & "pr.mdb"
    r3.Filters.Delete "T"
    E "Delete T"
    r3.Filters.Delete 0
    E "Delete 0"
    r3.Filters.Delete "Nope"
    E "Delete Nope"
    Filt r3, "deleted"
    r3.PopulatePartial P & "m.mdb"
    E "PopulatePartial 2"
    Set r3 = Nothing
    Rows "pr.mdb", "T"
    Rows "pr.mdb", "P"
    Rows "pr.mdb", "C"
    Set r3 = New JRO.Replica
    r3.ActiveConnection = Cn("r.mdb")
    Filt r3, "full"
    r3.Filters.Append "T", jrFilterTypeTable, "ID > 1"
    E "Append in a full replica"
    r3.PopulatePartial P & "m.mdb"
    E "PopulatePartial of a full replica"
    Set r3 = Nothing

    L "== 5 Synchronize direct, conflicts"
    Ex "m.mdb", "UPDATE T SET Name = 'ONE' WHERE ID = 1"
    Ex "r.mdb", "UPDATE T SET N = 22 WHERE ID = 2"
    Ex "r.mdb", "INSERT INTO T (ID, Name, N) VALUES (4, 'four', 4)"
    Set r = New JRO.Replica
    r.ActiveConnection = Cn("m.mdb")
    r.Synchronize P & "r.mdb", jrSyncTypeImpExp, jrSyncModeDirect
    E "Synchronize"
    Set r = Nothing
    Rows "m.mdb", "T"
    Rows "r.mdb", "T"
    Ex "m.mdb", "UPDATE T SET Name = 'M3' WHERE ID = 3"
    Ex "r.mdb", "UPDATE T SET Name = 'R3' WHERE ID = 3"
    Set r = New JRO.Replica
    r.ActiveConnection = Cn("r.mdb")
    r.Synchronize P & "m.mdb", jrSyncTypeExport, jrSyncModeDirect
    E "Synchronize export"
    Rows "m.mdb", "T"
    Rows "r.mdb", "T"
    r.Synchronize P & "m.mdb", jrSyncTypeImport, jrSyncModeDirect
    E "Synchronize import"
    Rows "m.mdb", "T"
    Rows "r.mdb", "T"
    Set rs = r.ConflictTables
    E "ConflictTables"
    s = ""
    If Not rs Is Nothing Then
        L "  ConflictTables: " & TypeName(rs) & " fields=" & rs.Fields.Count & " " & rs.Fields(0).Name & "," & rs.Fields(1).Name
        Do While Not rs.EOF
            s = s & " " & rs.Fields(0).Value & "->" & rs.Fields(1).Value
            rs.MoveNext
        Loop
        L "  rows:" & s
    End If
    Set r = Nothing
    Set r = New JRO.Replica
    r.ActiveConnection = Cn("m.mdb")
    Set rs = r.ConflictTables
    E "ConflictTables m"
    s = ""
    Do While Not rs.EOF
        s = s & " " & rs.Fields(0).Value & "->" & rs.Fields(1).Value
        rs.MoveNext
    Loop
    L "  m ConflictTables rows:" & s
    Rows "m.mdb", "T_Conflict"
    r.Synchronize P & "m.mdb"
    E "Synchronize default mode"
    r.Synchronize P & "m.mdb", jrSyncTypeImpExp, jrSyncModeDirect
    E "Synchronize with itself"
    r.Synchronize P & "m2.mdb", jrSyncTypeImpExp, jrSyncModeDirect
    E "Synchronize another set"
    r.Synchronize P & "nofile.mdb", jrSyncTypeImpExp, jrSyncModeDirect
    E "Synchronize missing"
    r.Synchronize P & "pl0.mdb", jrSyncTypeImpExp, jrSyncModeDirect
    E "Synchronize not replicable"
    r.Synchronize P & "r.mdb", 0, jrSyncModeDirect
    E "Synchronize type 0"
    r.Synchronize P & "r.mdb", jrSyncTypeImpExp, 0
    E "Synchronize mode 0"
    r.Synchronize P & "r.mdb", jrSyncTypeImpExp, 4
    E "Synchronize mode 4"
    r.Synchronize "NOSUCHSYNC", jrSyncTypeImpExp, jrSyncModeIndirect
    E "Synchronize indirect"
    r.Synchronize "http://localhost/m.mdb", jrSyncTypeImpExp, jrSyncModeInternet
    E "Synchronize internet"
    r.Synchronize P & "r.mdb", jrSyncTypeImpExp, jrSyncModeInternet
    E "Synchronize internet path"
    r.Synchronize "http://localhost/m.mdb", jrSyncTypeImpExp, jrSyncModeDirect
    E "Synchronize direct http"
    Set r = Nothing

    L "== 6 DesignMasterId"
    Set db = DBEngine.CreateDatabase(P & "m4.mdb", dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30))"
    db.Execute "INSERT INTO T VALUES (1, 'one')"
    db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
    db.MakeReplica P & "r4.mdb", "R4"
    db.Close
    E "m4"
    Set r = New JRO.Replica
    r.ActiveConnection = Cn("r4.mdb")
    Props r, "r4 before"
    r.DesignMasterId = r.ReplicaId
    E "DesignMasterId at a replica"
    s = r.ReplicaId
    Set r = Nothing
    Set r2 = New JRO.Replica
    r2.ActiveConnection = Cn("m4.mdb")
    r2.DesignMasterId = s
    E "DesignMasterId shared"
    Set r2 = Nothing
    Set r2 = New JRO.Replica
    r2.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Mode=Share Exclusive;Data Source=" & P & "m4.mdb"
    E "exclusive m4"
    r2.DesignMasterId = "bogus"
    E "DesignMasterId bogus"
    r2.DesignMasterId = s
    E "DesignMasterId"
    Props r2, "m4 after"
    r2.Synchronize P & "r4.mdb", jrSyncTypeImpExp, jrSyncModeDirect
    E "Synchronize after"
    Set r2 = Nothing
    Set db = DBEngine.OpenDatabase(P & "r4.mdb")
    L "  r4 DAO: DM=" & IIf(db.ReplicaID = db.DesignMasterID, "self", "other")
    db.Close
    Set db = DBEngine.OpenDatabase(P & "m4.mdb")
    L "  m4 DAO: DM=" & IIf(db.ReplicaID = db.DesignMasterID, "self", "other")
    db.Close
    E "DAO"

    L "== 7 CreateObject and late binding"
    Set o = CreateObject("JRO.Replica")
    E "CreateObject"
    L "  TypeName=" & TypeName(o)
    o.ActiveConnection = Cn("r.mdb")
    L "  ReplicaType=" & o.ReplicaType & " Filters.Count=" & o.Filters.Count
    E "late"
    Set cn1 = New ADODB.Connection
    cn1.Open Cn("m.mdb")
    Set o.ActiveConnection = cn1
    E "Set ActiveConnection"
    L "  same connection=" & (o.ActiveConnection Is cn1) & " ReplicaType=" & o.ReplicaType
    E "same"
    Set o = Nothing
    Set o = CreateObject("JRO.JetEngine")
    L "  TypeName=" & TypeName(o)
    E "JetEngine"
    o.RefreshCache cn1
    E "RefreshCache"
    cn1.Close
    o.RefreshCache cn1
    E "RefreshCache closed"
    Set o = Nothing

    L "== 8 JetEngine.CompactDatabase"
    Set db = DBEngine.CreateDatabase(P & "m3.mdb", dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30))"
    db.Execute "INSERT INTO T VALUES (1, 'one')"
    db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
    db.Close
    E "m3"
    Set je = New JRO.JetEngine
    je.CompactDatabase Cn("m3.mdb"), Cn("mc.mdb")
    E "CompactDatabase replica"
    Set r = New JRO.Replica
    r.ActiveConnection = Cn("mc.mdb")
    Props r, "mc"
    Set r = Nothing
    Rows "mc.mdb", "T"
    je.CompactDatabase Cn("m3.mdb"), Cn("mc.mdb")
    E "CompactDatabase existing"
    je.CompactDatabase Cn("nofile.mdb"), Cn("mc2.mdb")
    E "CompactDatabase missing"
    Set db = DBEngine.CreateDatabase(P & "pl.mdb", dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(30))"
    db.Execute "INSERT INTO T VALUES (1, 'one')"
    db.Close
    je.CompactDatabase Cn("pl.mdb"), Cn("plc.mdb") & ";Jet OLEDB:Engine Type=4"
    E "CompactDatabase to Jet 3"
    Rows "plc.mdb", "T"
    je.CompactDatabase Cn("m3.mdb"), Cn("mc2.mdb") & ";Jet OLEDB:Engine Type=4"
    E "CompactDatabase replica to Jet 3"
    je.CompactDatabase "Data Source=" & P & "pl.mdb", "Data Source=" & P & "mc2.mdb"
    E "CompactDatabase without provider"
    Set je = Nothing
    L "== end"
    Close #gF
End Sub
