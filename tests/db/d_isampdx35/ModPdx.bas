Attribute VB_Name = "ModPdx"
Option Explicit
' Phase 28 oracle i8: the Paradox ISAM of Jet through DAO (i1's Paradox part, more, the paths as <dir>).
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

Private Sub TableTest(ByVal db As DAO.Database, ByVal tn As String)
    Dim rs As DAO.Recordset
    On Error Resume Next
    Set rs = db.OpenRecordset(tn, dbOpenTable)
    If Err.Number Then Chk "table " & tn: Exit Sub
    Out "  table " & tn & ": updatable " & rs.Updatable & ", count " & rs.RecordCount & ", index '" & rs.Index & "'"
    rs.AddNew
    Chk "AddNew (table)"
    rs.Fields(0).Value = 88
    rs.Fields(1).Value = "Table add"
    rs.Update
    Chk "Update (table)"
    rs.CancelUpdate
    Err.Clear
    rs.MoveLast
    Out "  count now " & rs.RecordCount
    rs.Index = "PrimaryKey"
    Chk "Index = PrimaryKey"
    rs.Close
    Err.Clear
End Sub

Private Sub Probe(ByVal db As DAO.Database, ByVal nm As String, ByVal ty As String)
    Exe db, "CREATE TABLE " & nm & " (A " & ty & ")"
    Fields db, nm
End Sub

Sub Main()
    Dim src As DAO.Database, i As Integer
    gV = IIf(Left$(DBEngine.Version, 3) = "3.6", "36", "35")
    gDir = App.Path & "\out" & gV
    On Error Resume Next
    MkDir gDir
    Kill gDir & "\src.mdb"
    On Error GoTo 0
    gF = FreeFile
    Open App.Path & "\expected\d_isampdx35.txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    Set src = DBEngine.CreateDatabase(gDir & "\src.mdb", dbLangGeneral)
    src.Execute "CREATE TABLE T (ID LONG, Name TEXT(30), Amount CURRENCY, Rate DOUBLE, Born DATETIME, Ok BIT, Notes MEMO, Small SHORT, B BYTE, Sg SINGLE)"
    src.Execute "INSERT INTO T VALUES (1, 'Alpha', 12.5, 0.25, #2024-01-15 10:30:00#, True, 'memo one', 7, 200, 1.5)"
    src.Execute "INSERT INTO T VALUES (2, 'Beta, ""quoted""', -3, 1000000.125, #1999-12-31#, False, Null, -2, 0, -0.5)"
    src.Execute "INSERT INTO T VALUES (3, Null, Null, Null, Null, False, 'long ' & String(300, 'x'), Null, Null, Null)"
    src.Execute "CREATE TABLE Many (ID LONG, Name TEXT(40), V DOUBLE)"
    For i = 1 To 150
        src.Execute "INSERT INTO Many VALUES (" & i & ", 'row " & i & " " & String(i Mod 30, "z") & "', " & Trim$(Str$(i * 1.5)) & ")"
    Next
    Pdx src, "Paradox 3.x", "p3"
    Pdx src, "Paradox 4.x", "p4"
    Pdx src, "Paradox 5.x", "p5"
    Pdx src, "Paradox 7.x", "p7"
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
    Dump src, "SELECT COUNT(*) AS N FROM [" & nm & "]"
    src.TableDefs(nm).RefreshLink
    Chk "RefreshLink"
End Sub

Private Sub Pdx(ByVal src As DAO.Database, ByVal kind As String, ByVal sub_ As String)
    Dim db As DAO.Database, d As String
    Out "== " & kind
    d = gDir & "\" & sub_
    KillAll d
    Set db = Op(d, kind & ";")
    If db Is Nothing Then Exit Sub
    Exe db, "CREATE TABLE People (ID LONG, Name TEXT(20), Amount CURRENCY, Rate DOUBLE, Born DATETIME, Ok BIT, Notes MEMO, Small SHORT)"
    Exe db, "CREATE TABLE Plain (ID LONG, Name TEXT(20), Amount CURRENCY, Rate DOUBLE, Born DATETIME, Small SHORT)"
    Exe db, "INSERT INTO People VALUES (1, 'Alpha', 12.5, 0.25, #2024-01-15 10:30:00#, True, 'memo one', 7)"
    Exe db, "INSERT INTO People VALUES (2, 'Beta', -3, 1000000.125, #1999-12-31#, False, Null, -2)"
    Exe db, "INSERT INTO People (ID, Name) VALUES (3, 'Ελληνικά άλφα')"
    Exe db, "INSERT INTO People (ID, Notes) VALUES (4, 'a longer memo: ' & String(200, 'm'))"
    Exe db, "INSERT INTO Plain VALUES (1, 'One', 1.25, -0.5, #1900-03-01 23:59:59#, 32767)"
    Exe db, "INSERT INTO Plain VALUES (2, Null, Null, Null, Null, Null)"
    Probe db, "TBit", "BIT"
    Probe db, "TByte", "BYTE"
    Probe db, "TSingle", "SINGLE"
    Probe db, "TCounter", "COUNTER"
    Probe db, "TBin", "BINARY(10)"
    Probe db, "TLBin", "LONGBINARY"
    Probe db, "TText", "TEXT(255)"
    Probe db, "TMemo", "MEMO"
    Probe db, "TDate", "DATETIME"
    Exe db, "CREATE TABLE LongTableName1 (A TEXT(5))"
    Exe db, "CREATE TABLE [My Table] (A TEXT(5))"
    Exe db, "CREATE TABLE K1 (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(20))"
    Exe db, "CREATE TABLE K2 (ID LONG PRIMARY KEY, Name TEXT(20))"
    Exe db, "CREATE TABLE K3 (ID LONG, Name TEXT(20), CONSTRAINT PrimaryKey PRIMARY KEY (ID))"
    Exe db, "CREATE UNIQUE INDEX PrimaryKey ON Plain (ID) WITH PRIMARY"
    Exe db, "CREATE INDEX IxName ON Plain (Name)"
    Tables db
    Fields db, "People"
    Fields db, "Plain"
    Dump db, "SELECT * FROM People"
    Dump db, "SELECT * FROM Plain"
    Dump db, "SELECT ID, Name FROM People WHERE ID > 1 ORDER BY Name DESC"
    Exe db, "UPDATE People SET Name = 'X'"
    Exe db, "DELETE FROM People WHERE ID = 2"
    EditTest db, "SELECT ID, Name FROM People"
    TableTest db, "People"
    Exe db, "ALTER TABLE Plain ADD COLUMN Extra TEXT(5)"
    Exe db, "ALTER TABLE Plain DROP COLUMN Small"
    Fields db, "Plain"
    Exe db, "SELECT * INTO Copy1 FROM People"
    Exe db, "INSERT INTO Plain (ID, Name) SELECT ID, Name FROM People"
    Dump db, "SELECT * FROM Plain"
    Exe db, "DROP TABLE TByte"
    Tables db
    db.Close
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & d & "].Exp FROM T"
    Dump src, "SELECT * FROM [" & kind & ";DATABASE=" & d & "].Exp"
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & d & "].Many FROM Many"
    Exe src, "INSERT INTO [" & kind & ";DATABASE=" & d & "].Many SELECT * FROM Many WHERE ID <= 60"
    Dump src, "SELECT COUNT(*) AS N, SUM(ID) AS S, MAX(Name) AS M FROM [" & kind & ";DATABASE=" & d & "].Many"
    Dump src, "SELECT * FROM [" & kind & ";DATABASE=" & d & "].Many WHERE ID IN (1, 26, 27, 100, 150)"
    LinkTest src, "L" & sub_, kind & ";DATABASE=" & d, "Exp"
    Set db = Op(d, kind & ";")
    If Not db Is Nothing Then Tables db: Dump db, "SELECT * FROM Exp": Dump db, "SELECT COUNT(*) AS N FROM Many": db.Close
End Sub
