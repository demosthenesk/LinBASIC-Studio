Attribute VB_Name = "ModRep"
Option Explicit
' d_rep53b (Phase 53): the design changes of a Design Master step by step - the OrdinalPosition of new fields, the
' Gen_ fields of memos, DAO fields, indexes and properties, renames, a relation, a query, a local table made
' replicable - and what a replica has after Synchronize. Expected: the output of VB6 (VB-TESTS/DEV-53).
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

Private Sub Gens(ByVal fn As String, ByVal t As String, ByVal cols As String)
    Dim db As DAO.Database, rs As DAO.Recordset, s As String, f As DAO.Field
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    Set rs = db.OpenRecordset("SELECT " & cols & " FROM [" & t & "]", dbOpenSnapshot)
    If Err.Number <> 0 Then E "gens " & t: db.Close: Exit Sub
    s = "  gens " & fn & " " & t & ":"
    Do While Not rs.EOF
        s = s & " "
        For Each f In rs.Fields
            s = s & f.Value & "/"
        Next
        rs.MoveNext
    Loop
    L s
    rs.Close
    db.Close
End Sub

Private Sub Ords(ByVal fn As String, ByVal t As String)
    Dim db As DAO.Database
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(P & fn)
    Fields db, t
    db.Close
End Sub

Sub Main()
    Dim db As DAO.Database, dr As DAO.Database, td As DAO.TableDef, f As Variant, fd As DAO.Field, ix As DAO.Index, rl As DAO.Relation, qd As DAO.QueryDef
    P = App.Path & "\"
    On Error Resume Next
    If Dir(P & "expected", vbDirectory) = "" Then MkDir P & "expected"
    Kill P & "*.mdb"
    Err.Clear
    gF = FreeFile
    Open P & "expected\d_rep53b.txt" For Output As #gF

    L "== A set"
    Set db = DBEngine.CreateDatabase(P & "m.mdb", dbLangGeneral, dbVersion40)
    Ex db, "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, A TEXT(10), M MEMO, B LONG)"
    Ex db, "CREATE TABLE U (ID LONG CONSTRAINT PKU PRIMARY KEY, A TEXT(10))"
    Ex db, "CREATE TABLE V (ID LONG CONSTRAINT PKV PRIMARY KEY, TID LONG, W TEXT(10))"
    Ex db, "INSERT INTO T VALUES (1, 'a1', 'm1', 1)"
    Ex db, "INSERT INTO T VALUES (2, 'a2', 'm2', 2)"
    Ex db, "INSERT INTO U VALUES (1, 'u1')"
    Ex db, "INSERT INTO V VALUES (1, 1, 'v1')"
    db.Properties.Append db.CreateProperty("Replicable", dbText, "T")
    E "Replicable"
    db.Close
    Ords "m.mdb", "T"
    Gens "m.mdb", "T", "ID, s_Generation, Gen_M"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    db.MakeReplica P & "r.mdb", "R"
    E "MakeReplica"
    db.Close
    Gens "m.mdb", "T", "ID, s_Generation, Gen_M"
    Gens "r.mdb", "T", "ID, s_Generation, Gen_M"
    ExF "m.mdb", "UPDATE T SET M = 'm1x' WHERE ID = 1"
    ExF "m.mdb", "UPDATE T SET B = 22 WHERE ID = 2"
    ExF "m.mdb", "INSERT INTO T (ID, A, M, B) VALUES (3, 'a3', 'm3', 3)"
    ExF "m.mdb", "INSERT INTO T (ID, A, B) VALUES (4, 'a4', 4)"
    Gens "m.mdb", "T", "ID, s_Generation, Gen_M"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "sync A"
    Gens "m.mdb", "T", "ID, s_Generation, Gen_M"
    Gens "r.mdb", "T", "ID, s_Generation, Gen_M"
    ExF "r.mdb", "UPDATE T SET M = 'm2r' WHERE ID = 2"
    Sync "r.mdb", "m.mdb", dbRepImpExpChanges, "sync A2"
    Gens "m.mdb", "T", "ID, s_Generation, Gen_M"
    Gens "r.mdb", "T", "ID, s_Generation, Gen_M"

    L "== B add columns"
    ExF "m.mdb", "ALTER TABLE T ADD COLUMN C TEXT(5)"
    Ords "m.mdb", "T"
    ExF "m.mdb", "ALTER TABLE U ADD COLUMN C TEXT(5)"
    Ords "m.mdb", "U"
    ExF "m.mdb", "ALTER TABLE T ADD COLUMN D LONG"
    Ords "m.mdb", "T"
    L "== C drop columns"
    ExF "m.mdb", "ALTER TABLE T DROP COLUMN A"
    Ords "m.mdb", "T"
    ExF "m.mdb", "ALTER TABLE U DROP COLUMN A"
    Ords "m.mdb", "U"
    L "== D a memo added"
    ExF "m.mdb", "ALTER TABLE T ADD COLUMN N2 MEMO"
    Ords "m.mdb", "T"
    Gens "m.mdb", "T", "ID, s_Generation, Gen_M, Gen_N2"
    L "== E DAO fields and indexes"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    Set td = db.TableDefs("T")
    td.Fields.Append td.CreateField("E", dbInteger)
    E "Fields.Append"
    td.Fields.Delete "D"
    E "Fields.Delete"
    Set ix = td.CreateIndex("ixE")
    ix.Fields.Append ix.CreateField("E")
    ix.Unique = True
    td.Indexes.Append ix
    E "Indexes.Append"
    Set ix = td.CreateIndex("ixC")
    ix.Fields.Append ix.CreateField("C", dbText)
    ix.IgnoreNulls = True
    td.Indexes.Append ix
    E "Indexes.Append 2"
    td.Indexes.Delete "ixE"
    E "Indexes.Delete"
    db.Close
    Ords "m.mdb", "T"
    L "== F properties"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    Set td = db.TableDefs("T")
    td.Fields("C").DefaultValue = "'z'"
    E "DefaultValue"
    td.Fields("C").Required = True
    E "Required"
    td.Fields("C").ValidationRule = "<> 'q'"
    E "ValidationRule"
    td.Fields("E").Properties.Append td.Fields("E").CreateProperty("Description", dbText, "the E")
    E "Description"
    td.Properties.Append td.CreateProperty("Description", dbText, "table T")
    E "td Description"
    db.Close
    L "== G renames"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    db.TableDefs("T").Fields("C").Name = "C2"
    E "field Name"
    db.TableDefs("V").Name = "V2"
    E "table Name"
    db.Close
    L "== H relation, query, a local table made replicable with a memo"
    Set db = DBEngine.OpenDatabase(P & "m.mdb")
    Set rl = db.CreateRelation("TV", "T", "V2", 0)
    rl.Fields.Append rl.CreateField("ID")
    rl.Fields("ID").ForeignName = "TID"
    db.Relations.Append rl
    E "Relations.Append"
    Set qd = db.CreateQueryDef("Q1", "SELECT * FROM T WHERE ID > 1")
    E "QueryDef"
    Ex db, "CREATE TABLE W (K LONG CONSTRAINT PKW PRIMARY KEY, O LONGBINARY, Z MEMO)"
    Ex db, "INSERT INTO W (K, Z) VALUES (1, 'z1')"
    db.Close
    SetRep "m.mdb", "W", "T"
    Ords "m.mdb", "W"
    Gens "m.mdb", "W", "K, s_Generation, Gen_O, Gen_Z"
    L "== I sync"
    Sync "m.mdb", "r.mdb", dbRepImpExpChanges, "sync I"
    Info "r.mdb", "T", "U", "V2", "W"
    Gens "r.mdb", "T", "ID, s_Generation, Gen_M, Gen_N2"
    Gens "r.mdb", "W", "K, s_Generation, Gen_O, Gen_Z"
    Set dr = DBEngine.OpenDatabase(P & "r.mdb")
    For Each qd In dr.QueryDefs
        L "  query " & qd.Name & ": " & qd.SQL
    Next
    For Each td In dr.TableDefs
        If td.Name = "T" Then L "  T Description=" & PV(td, "Description") & " E Description=" & PV(td.Fields("E"), "Description") & " C2 DefaultValue=" & td.Fields("C2").DefaultValue & " Required=" & td.Fields("C2").Required & " ValidationRule=" & td.Fields("C2").ValidationRule
    Next
    dr.Close
    L "== end"
    Close #gF
End Sub
