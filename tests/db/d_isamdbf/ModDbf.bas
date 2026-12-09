Attribute VB_Name = "ModDbf"
Option Explicit
' Phase 28 oracle i4: the dBASE and FoxPro ISAMs of Jet through DAO (i1 with the paths as <dir>, the files made).
' DAO 3.6 (Jet 4.0) writes out36\, DAO 3.51 (Jet 3.5) out35\.

Private gF As Integer, gDir As String, gV As String

Private Sub Out(ByVal s As String)
    Print #gF, Replace(s, App.Path, "<dir>")
End Sub

Private Sub Chk(ByVal what As String)
    If Err.Number Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok " & what
    End If
End Sub

Private Function V(ByVal x As Variant) As String
    If IsNull(x) Then V = "<null>": Exit Function
    If IsEmpty(x) Then V = "<empty>": Exit Function
    Select Case VarType(x)
    Case vbDate: V = "#" & Format$(x, "yyyy-mm-dd hh:nn:ss") & "#"
    Case vbString: V = "'" & x & "'"
    Case vbBoolean: V = IIf(x, "True", "False")
    Case vbByte, vbInteger, vbLong, vbSingle, vbDouble, vbCurrency, vbDecimal: V = Trim$(Str$(x))
    Case vbArray + vbByte: V = "<bytes " & (UBound(x) + 1) & ">"
    Case Else: V = "<" & TypeName(x) & ">"
    End Select
End Function

Private Sub PutText(ByVal p As String, ByVal s As String)
    Dim f As Integer
    On Error Resume Next
    Kill p
    On Error GoTo 0
    f = FreeFile
    Open p For Output As #f
    Print #f, s;
    Close #f
End Sub

Private Sub KillAll(ByVal d As String)
    On Error Resume Next
    Kill d & "\*.*"
    MkDir d
    Err.Clear
End Sub

Private Sub Tables(ByVal db As DAO.Database)
    Dim t As DAO.TableDef, s As String
    On Error Resume Next
    db.TableDefs.Refresh
    For Each t In db.TableDefs
        If (t.Attributes And dbSystemObject) = 0 Then s = s & " [" & t.Name & "]"
    Next
    Out "  tables:" & s
    If Err.Number Then Chk "TableDefs"
End Sub

Private Sub Fields(ByVal db As DAO.Database, ByVal tn As String)
    Dim t As DAO.TableDef, f As DAO.Field, s As String, ix As DAO.Index
    On Error Resume Next
    Set t = db.TableDefs(tn)
    If Err.Number Then Chk "TableDefs(" & tn & ")": Exit Sub
    For Each f In t.Fields
        s = s & " " & f.Name & ":" & f.Type & "/" & f.Size
    Next
    Out "  fields of " & tn & ":" & s
    If Err.Number Then Chk "Fields": Exit Sub
    s = ""
    For Each ix In t.Indexes
        s = s & " " & ix.Name & "(" & ix.Fields & IIf(ix.Primary, " P", "") & IIf(ix.Unique, " U", "") & ")"
    Next
    If Err.Number Then Chk "Indexes" Else Out "  indexes:" & s
    Out "  updatable " & t.Updatable & ", connect '" & t.Connect & "', source '" & t.SourceTableName & "'"
    Err.Clear
End Sub

Private Sub Dump(ByVal db As DAO.Database, ByVal sql As String)
    Dim rs As DAO.Recordset, s As String, i As Integer, n As Long
    On Error Resume Next
    Set rs = db.OpenRecordset(sql, dbOpenDynaset)
    If Err.Number Then
        Out "  dump " & sql & ": " & Err.Number & " " & Err.Description
        Err.Clear
        Set rs = db.OpenRecordset(sql, dbOpenSnapshot)
        If Err.Number Then Chk "snapshot " & sql: Exit Sub
        Out "  (snapshot)"
    End If
    s = ""
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & ":" & rs.Fields(i).Type & "/" & rs.Fields(i).Size
    Next
    Out "  " & sql & " ->" & s & " updatable " & rs.Updatable
    Do While Not rs.EOF
        s = ""
        For i = 0 To rs.Fields.Count - 1
            s = s & IIf(i, "|", "") & V(rs.Fields(i).Value)
        Next
        Out "    " & s
        n = n + 1
        If n > 40 Then Exit Do
        rs.MoveNext
    Loop
    If Err.Number Then Chk "read"
    rs.Close
End Sub

Private Sub Exe(ByVal db As DAO.Database, ByVal sql As String)
    On Error Resume Next
    db.Execute sql, dbFailOnError
    If Err.Number Then
        Out "  ! " & sql & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok " & sql & " (" & db.RecordsAffected & ")"
    End If
End Sub

Private Function Op(ByVal path As String, ByVal con As String) As DAO.Database
    On Error Resume Next
    Set Op = DBEngine.OpenDatabase(path, False, False, con)
    If Err.Number Then
        Out "  ! OpenDatabase '" & path & "' " & con & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok OpenDatabase '" & path & "' " & con & " name '" & Op.Name & "' connect '" & Op.Connect & "' updatable " & Op.Updatable
    End If
End Function

Private Sub EditTest(ByVal db As DAO.Database, ByVal sql As String)
    Dim rs As DAO.Recordset
    On Error Resume Next
    Set rs = db.OpenRecordset(sql, dbOpenDynaset)
    If Err.Number Then Chk "open " & sql: Exit Sub
    rs.MoveFirst
    rs.Edit
    Chk "Edit first of " & sql
    rs.Fields(1).Value = "Edited"
    Chk "set field"
    rs.Update
    Chk "Update"
    rs.CancelUpdate
    Err.Clear
    rs.Delete
    Chk "Delete"
    rs.AddNew
    Chk "AddNew"
    rs.Fields(0).Value = 77
    rs.Fields(1).Value = "Added"
    rs.Update
    Chk "Update of AddNew"
    rs.Close
    Err.Clear
End Sub

Sub Main()
    Dim src As DAO.Database
    gV = IIf(Left$(DBEngine.Version, 3) = "3.6", "36", "35")
    gDir = App.Path & "\out" & gV
    KillAll gDir
    gF = FreeFile
    Open App.Path & "\expected\d_isamdbf" & IIf(gV = "35", "35", "") & ".txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    On Error Resume Next
    Kill gDir & "\src.mdb"
    On Error GoTo 0
    Set src = DBEngine.CreateDatabase(gDir & "\src.mdb", dbLangGeneral)
    src.Execute "CREATE TABLE T (ID LONG, Name TEXT(30), Amount CURRENCY, Rate DOUBLE, Born DATETIME, Ok BIT, Notes MEMO, Small SHORT, B BYTE, Sg SINGLE)"
    src.Execute "INSERT INTO T VALUES (1, 'Alpha', 12.5, 0.25, #2024-01-15 10:30:00#, True, 'memo one', 7, 200, 1.5)"
    src.Execute "INSERT INTO T VALUES (2, 'Beta, ""quoted""', -3, 1000000.125, #1999-12-31#, False, Null, -2, 0, -0.5)"
    src.Execute "INSERT INTO T VALUES (3, Null, Null, Null, Null, False, 'long ' & String(300, 'x'), Null, Null, Null)"
    XBase src, "dBASE III", "d3"
    XBase src, "dBASE IV", "d4"
    XBase src, "dBASE 5.0", "d5"
    XBase src, "FoxPro 2.0", "f20"
    XBase src, "FoxPro 2.5", "f25"
    XBase src, "FoxPro 2.6", "f26"
    XBase src, "FoxPro 3.0", "f30"
    src.Close
    Out "== end"
    Close #gF
End Sub

Private Sub LinkTest(ByVal src As DAO.Database, ByVal nm As String, ByVal con As String, ByVal st As String)
    Dim t As DAO.TableDef
    On Error Resume Next
    Out "  -- link " & nm & " -> " & con & " " & st
    src.TableDefs.Delete nm
    Err.Clear
    Set t = src.CreateTableDef(nm)
    t.Connect = con
    t.SourceTableName = st
    src.TableDefs.Append t
    Chk "Append link " & nm
    Fields src, nm
    Dump src, "SELECT * FROM [" & nm & "]"
    Exe src, "INSERT INTO [" & nm & "] SELECT TOP 1 * FROM [" & nm & "]"
    src.TableDefs(nm).RefreshLink
    Chk "RefreshLink"
End Sub

Private Sub XBase(ByVal src As DAO.Database, ByVal kind As String, ByVal sub_ As String)
    Dim db As DAO.Database, d As String, rs As DAO.Recordset
    Out "== " & kind
    d = gDir & "\" & sub_: KillAll d
    Set db = Op(d, kind & ";")
    If db Is Nothing Then Exit Sub
    Exe db, "CREATE TABLE People (ID LONG, Name TEXT(20), Amount CURRENCY, Rate DOUBLE, Born DATETIME, Ok BIT, Notes MEMO, Small SHORT, B BYTE, Sg SINGLE)"
    Exe db, "INSERT INTO People VALUES (1, 'Alpha', 12.5, 0.25, #2024-01-15 10:30:00#, True, 'memo one', 7, 200, 1.5)"
    Exe db, "INSERT INTO People VALUES (2, 'Beta', -3, 1000000.125, #1999-12-31#, False, Null, -2, 0, -0.5)"
    Exe db, "INSERT INTO People VALUES (3, Null, Null, Null, Null, False, 'long memo', Null, Null, Null)"
    Exe db, "INSERT INTO People (ID, Name) VALUES (4, 'Ελληνικά άλφα')"
    Tables db
    Fields db, "People"
    Dump db, "SELECT * FROM People"
    Exe db, "UPDATE People SET Name = 'Gamma' WHERE ID = 3"
    Exe db, "DELETE FROM People WHERE ID = 2"
    Dump db, "SELECT ID, Name FROM People"
    Exe db, "CREATE INDEX IxName ON People (Name)"
    Exe db, "CREATE UNIQUE INDEX IxID ON People (ID)"
    Exe db, "CREATE INDEX IxBoth ON People (Name, ID DESC)"
    Fields db, "People"
    EditTest db, "SELECT ID, Name FROM People"
    On Error Resume Next
    Set rs = db.OpenRecordset("People", dbOpenTable)
    If Err.Number Then
        Chk "table-type People"
    Else
        rs.Index = "IxID"
        Chk "Index IxID"
        rs.Seek "=", 3
        Chk "Seek 3"
        If Not rs.NoMatch Then Out "  found " & V(rs!Name) Else Out "  nomatch"
        Out "  RecordCount " & rs.RecordCount
        rs.Close
    End If
    Err.Clear
    On Error GoTo 0
    Exe db, "ALTER TABLE People ADD COLUMN Extra TEXT(5)"
    Exe db, "CREATE TABLE [Long Name Table] (A LONG)"
    Exe db, "CREATE TABLE T2 (A LONG CONSTRAINT PK PRIMARY KEY)"
    Exe db, "DROP INDEX IxName ON People"
    Exe db, "SELECT * INTO Copy1 FROM People"
    Dump db, "SELECT * FROM People"
    Tables db
    db.Close
    Files d
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & d & "].Exp FROM T"
    Dump src, "SELECT * FROM [" & kind & ";DATABASE=" & d & "].Exp"
    LinkTest src, "L" & sub_, kind & ";DATABASE=" & d, "People"
    Files d
End Sub

Private Sub Files(ByVal d As String)
    Dim f As String, s As String
    f = Dir$(d & "\*.*")
    Do While Len(f)
        s = s & " " & f & "=" & FileLen(d & "\" & f)
        f = Dir$()
    Loop
    Out "  files:" & s
End Sub

