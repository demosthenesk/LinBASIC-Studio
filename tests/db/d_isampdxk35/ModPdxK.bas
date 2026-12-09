Attribute VB_Name = "ModPdxK"
Option Explicit
' Phase 28 oracle i10: Paradox keyed tables (Jet 3.5 makes them; a big one, two key fields; Jet 4 changes one),
' memos of many sizes (the .MB).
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
    Dim t As DAO.TableDef, s As String, nm() As String, n As Integer, i As Integer, j As Integer, x As String
    On Error Resume Next
    db.TableDefs.Refresh
    ReDim nm(0)
    For Each t In db.TableDefs
        If (t.Attributes And dbSystemObject) = 0 Then ReDim Preserve nm(n): nm(n) = t.Name: n = n + 1
    Next
    ' (LinBASIC test: sorted - Jet 3.5 lists Paradox tables in the order of the folder of the VM's share)
    For i = 0 To n - 2
        For j = i + 1 To n - 1
            If UCase$(nm(j)) < UCase$(nm(i)) Then x = nm(i): nm(i) = nm(j): nm(j) = x
        Next
    Next
    For i = 0 To n - 1
        s = s & " [" & nm(i) & "]"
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

Private Sub CopyKeyed(ByVal fromd As String, ByVal tod As String, ByVal tn As String)
    On Error Resume Next
    MkDir tod
    Kill tod & "\*.*"
    FileCopy fromd & "\" & tn & ".DB", tod & "\" & tn & ".DB"
    FileCopy fromd & "\" & tn & ".PX", tod & "\" & tn & ".PX"
    Chk "copy " & tn
End Sub

Sub Main()
    Dim src As DAO.Database, db As DAO.Database, i As Long, k As Long, d As String, v As Variant
    gV = IIf(Left$(DBEngine.Version, 3) = "3.6", "36", "35")
    gDir = App.Path & "\out" & gV
    On Error Resume Next
    MkDir gDir
    Kill gDir & "\src.mdb"
    On Error GoTo 0
    gF = FreeFile
    Open App.Path & "\expected\d_isampdxk35.txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    Set src = DBEngine.CreateDatabase(gDir & "\src.mdb", dbLangGeneral)
    src.Execute "CREATE TABLE M (ID LONG, Notes MEMO, Pic LONGBINARY)"
    For Each v In Array(10, 16, 17, 100, 1000, 2000, 2048, 2100, 3000, 3700, 3760, 3800, 4100, 5000, 9000, 70000)
        src.Execute "INSERT INTO M (ID, Notes) VALUES (" & v & ", String(" & v & ", 'a'))"
    Next
    For Each v In Array("4", "5")
        Out "== memo sizes Paradox " & v & ".x"
        d = gDir & "\m" & v
        KillAll d
        Exe src, "SELECT * INTO [Paradox " & v & ".x;DATABASE=" & d & "].M FROM M"
        Dump src, "SELECT ID, Len(Notes) AS L, Left(Notes, 3) AS S, Right(Notes, 3) AS E FROM [Paradox " & v & ".x;DATABASE=" & d & "].M"
    Next
    If gV = "35" Then
        Out "== keyed big"
        d = gDir & "\kb"
        KillAll d
        Set db = Op(d, "Paradox 5.x;")
        Exe db, "CREATE TABLE KB (ID LONG, Name TEXT(200), CONSTRAINT PrimaryKey PRIMARY KEY (ID))"
        For i = 1 To 3001
            k = (i * 7919) Mod 3001
            db.Execute "INSERT INTO KB VALUES (" & k & ", 'n" & k & "')"
        Next
        Exe db, "DELETE FROM KB WHERE ID > 2900"
        Exe db, "UPDATE KB SET Name = 'upd' WHERE ID = 1500"
        Dump db, "SELECT COUNT(*) AS N, MIN(ID) AS A, MAX(ID) AS B FROM KB"
        Dump db, "SELECT * FROM KB WHERE ID IN (0, 1, 2, 1500, 2900, 2901)"
        db.Close
        Out "== keyed two fields"
        d = gDir & "\k2"
        KillAll d
        Set db = Op(d, "Paradox 4.x;")
        Exe db, "CREATE TABLE K2 (A TEXT(10), B LONG, C TEXT(5), CONSTRAINT PrimaryKey PRIMARY KEY (A, B))"
        Exe db, "INSERT INTO K2 VALUES ('b', 2, 'x')"
        Exe db, "INSERT INTO K2 VALUES ('a', 9, 'y')"
        Exe db, "INSERT INTO K2 VALUES ('b', 1, 'z')"
        Exe db, "INSERT INTO K2 VALUES ('B', 1, 'w')"
        Exe db, "INSERT INTO K2 VALUES ('¢', 1, 'g')"
        Exe db, "INSERT INTO K2 (B, C) VALUES (5, 'n')"
        Fields db, "K2"
        Dump db, "SELECT * FROM K2"
        db.Close
        Out "== keyed small for Jet 4"
        d = gDir & "\kw"
        KillAll d
        Set db = Op(d, "Paradox 5.x;")
        Exe db, "CREATE TABLE K (ID LONG, Name TEXT(20), Born DATETIME, CONSTRAINT PrimaryKey PRIMARY KEY (ID))"
        Exe db, "INSERT INTO K VALUES (3, 'C', #2024-01-15 10:30:00#)"
        Exe db, "INSERT INTO K VALUES (1, 'A', Null)"
        db.Close
        Out "== key not first"
        d = gDir & "\kn"
        KillAll d
        Set db = Op(d, "Paradox 5.x;")
        Exe db, "CREATE TABLE KN (Name TEXT(20), ID LONG, CONSTRAINT PrimaryKey PRIMARY KEY (ID))"
        Exe db, "CREATE TABLE KM (ID LONG, Notes MEMO, CONSTRAINT PrimaryKey PRIMARY KEY (ID))"
        Exe db, "INSERT INTO KM VALUES (1, 'memo of a keyed table')"
        Exe db, "CREATE TABLE KE (ID LONG, Name TEXT(20))"
        Exe db, "CREATE UNIQUE INDEX PrimaryKey ON KE (ID) WITH PRIMARY"
        Exe db, "CREATE INDEX IxName ON KM (Notes)"
        Exe db, "DROP TABLE KM"
        Tables db
        db.Close
    Else
        Out "== Jet 4 on a keyed table of Jet 3.5"
        d = gDir & "\kw"
        CopyKeyed App.Path & "\out35\kw", d, "K"
        Set db = Op(d, "Paradox 5.x;")
        If Not db Is Nothing Then
            Fields db, "K"
            Dump db, "SELECT * FROM K"
            Exe db, "INSERT INTO K VALUES (5, 'E', #2000-02-29#)"
            Exe db, "INSERT INTO K VALUES (2, 'B', Null)"
            Exe db, "INSERT INTO K VALUES (2, 'dup', Null)"
            Exe db, "UPDATE K SET Name = 'C2' WHERE ID = 3"
            Exe db, "DELETE FROM K WHERE ID = 1"
            Dump db, "SELECT * FROM K"
            EditTest db, "SELECT ID, Name FROM K"
            Dump db, "SELECT * FROM K"
            Exe db, "CREATE INDEX IxName ON K (Name)"
            Exe db, "DROP TABLE K"
            Tables db
            db.Close
        End If
    End If
    src.Close
    Out "== end"
    Close #gF
End Sub
