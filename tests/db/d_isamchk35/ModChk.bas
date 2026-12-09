Attribute VB_Name = "ModChk"
Option Explicit
' Phase 28 oracle i5: (A) the names of the fields of a SELECT in an .mdb, a TableDef held across CREATE INDEX;
' (B) dBASE: SQL DELETE then INSERT, AddNew after Edit; (C) the dBASE / FoxPro files LinBASIC made, read by Jet.

Private gF As Integer, gV As String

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

Private Sub KillAll(ByVal d As String)
    On Error Resume Next
    Kill d & "\*.*"
    MkDir d
    Err.Clear
End Sub

Private Sub Dump(ByVal db As DAO.Database, ByVal sql As String)
    Dim rs As DAO.Recordset, s As String, i As Integer, n As Long
    On Error Resume Next
    Set rs = db.OpenRecordset(sql, dbOpenSnapshot)
    If Err.Number Then Chk "open " & sql: Exit Sub
    s = ""
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & ":" & rs.Fields(i).Type & "/" & rs.Fields(i).Size
    Next
    Out "  " & sql & " ->" & s
    Do While Not rs.EOF
        s = ""
        For i = 0 To rs.Fields.Count - 1
            s = s & IIf(i, "|", "") & V(rs.Fields(i).Value)
        Next
        Out "    " & s
        n = n + 1
        If n > 60 Then Exit Do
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

Private Sub Ixs(ByVal t As DAO.TableDef, ByVal what As String)
    Dim ix As DAO.Index, s As String
    On Error Resume Next
    For Each ix In t.Indexes
        s = s & " " & ix.Name & "(" & ix.Fields & IIf(ix.Primary, " P", "") & IIf(ix.Unique, " U", "") & ")"
    Next
    If Err.Number Then Chk "Indexes " & what Else Out "  indexes " & what & ":" & s
End Sub

Private Sub PartA()
    Dim db As DAO.Database, td As DAO.TableDef, p As String
    Out "== A: mdb"
    p = App.Path & "\a" & gV & ".mdb"
    On Error Resume Next
    Kill p
    On Error GoTo 0
    Set db = DBEngine.CreateDatabase(p, dbLangGeneral)
    Exe db, "CREATE TABLE T (ID LONG, Name TEXT(20), Amount DOUBLE)"
    Exe db, "INSERT INTO T VALUES (1, 'Alpha', 2.5)"
    Exe db, "INSERT INTO T VALUES (2, 'Beta', -1)"
    Dump db, "SELECT id, NAME FROM T"
    Dump db, "SELECT t.name, T.AMOUNT FROM T"
    Dump db, "SELECT * FROM T WHERE id = 1"
    Dump db, "SELECT name AS nm, amount * 2 FROM T WHERE ID = 2"
    Dump db, "SELECT DISTINCT name FROM T"
    Dump db, "SELECT name FROM T UNION SELECT NAME FROM T"
    Dump db, "SELECT Max(amount), Count(*) FROM T"
    Set td = db.TableDefs("T")
    Ixs td, "before"
    Exe db, "CREATE INDEX IxName ON T (Name)"
    Ixs td, "held"
    Ixs db.TableDefs("T"), "again"
    db.TableDefs.Refresh
    Ixs db.TableDefs("T"), "refreshed"
    Exe db, "ALTER TABLE T ADD COLUMN Extra TEXT(5)"
    Out "  fields held " & td.Fields.Count & ", again " & db.TableDefs("T").Fields.Count
    db.Close
End Sub

Private Sub PartB()
    Dim db As DAO.Database, rs As DAO.Recordset, d As String
    Out "== B: dBASE IV"
    d = App.Path & "\b" & gV
    KillAll d
    Set db = DBEngine.OpenDatabase(d, False, False, "dBASE IV;")
    Exe db, "CREATE TABLE P (ID LONG, Name TEXT(10), Amt DOUBLE, Ok BIT, Notes MEMO)"
    Exe db, "INSERT INTO P VALUES (1, 'One', 1.5, True, 'm1')"
    Exe db, "INSERT INTO P VALUES (2, 'Two', 2.5, True, 'm2')"
    Exe db, "INSERT INTO P VALUES (3, 'Three', 3.5, False, Null)"
    Exe db, "DELETE FROM P WHERE ID = 2"
    Exe db, "INSERT INTO P (ID) VALUES (9)"
    Dump db, "SELECT * FROM P"
    Dump db, "SELECT id, name, AMT FROM P WHERE ID < 5"
    On Error Resume Next
    Set rs = db.OpenRecordset("SELECT ID, Name FROM P", dbOpenDynaset)
    rs.MoveFirst
    rs.Edit
    rs!Name = "Uno"
    rs.Update
    rs.AddNew
    rs!ID = 10
    rs.Update
    Chk "AddNew after Edit"
    rs.FindFirst "ID = 3"
    rs.Delete
    Chk "Delete 3"
    rs.Close
    On Error GoTo 0
    Exe db, "INSERT INTO P (ID, Name) VALUES (11, 'Eleven')"
    Dump db, "SELECT * FROM P"
    On Error Resume Next
    Set rs = db.OpenRecordset("SELECT ID FROM P WHERE ID = 9", dbOpenDynaset)
    rs.Delete
    rs.AddNew
    rs!ID = 12
    rs.Update
    Chk "AddNew after Delete of 9"
    rs.Close
    On Error GoTo 0
    Dump db, "SELECT * FROM P"
    Set rs = db.OpenRecordset("P", dbOpenTable)
    Out "  table RecordCount " & rs.RecordCount
    rs.Close
    db.Close
End Sub

Private Sub ReadDir(ByVal d As String, ByVal kind As String)
    Dim db As DAO.Database, t As DAO.TableDef, f As DAO.Field, s As String, ix As DAO.Index
    Dim rs As DAO.Recordset, names() As String, n As Integer, i As Integer
    Out "-- " & kind & " " & d
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(d, False, True, kind & ";")
    If Err.Number Then Chk "OpenDatabase": Exit Sub
    For Each t In db.TableDefs
        If (t.Attributes And dbSystemObject) = 0 Then n = n + 1: ReDim Preserve names(1 To n): names(n) = t.Name
    Next
    For i = 1 To n
        Set t = db.TableDefs(names(i))
        s = ""
        For Each f In t.Fields
            s = s & " " & f.Name & ":" & f.Type & "/" & f.Size
        Next
        Out "  table " & names(i) & ":" & s
        Ixs t, names(i)
        Dump db, "SELECT * FROM [" & names(i) & "]"
        For Each ix In t.Indexes
            Set rs = db.OpenRecordset(names(i), dbOpenTable)
            rs.Index = ix.Name
            If Err.Number Then
                Chk "Index " & ix.Name
            Else
                s = "  order " & ix.Name & ":"
                Do While Not rs.EOF
                    s = s & " " & V(rs.Fields(0).Value)
                    rs.MoveNext
                Loop
                Out s
                rs.MoveFirst
                rs.Seek ">=", rs.Fields(ix.Fields(0).Name).Value
                If Err.Number Then Chk "Seek" Else Out "  seek first: " & IIf(rs.NoMatch, "nomatch", V(rs.Fields(0).Value))
            End If
            rs.Close
            Err.Clear
        Next
    Next
    db.Close
    Err.Clear
End Sub

Private Sub PartC()
    Dim base As String
    Out "== C: the files of LinBASIC"
    base = App.Path & "\ours" & gV
    ReadDir base & "\d3", "dBASE III"
    ReadDir base & "\d4", "dBASE IV"
    ReadDir base & "\d5", "dBASE 5.0"
    If gV = "35" Then
        ReadDir base & "\f20", "FoxPro 2.0"
        ReadDir base & "\f25", "FoxPro 2.5"
        ReadDir base & "\f26", "FoxPro 2.6"
        ReadDir base & "\f30", "FoxPro 3.0"
    End If
End Sub

Sub Main()
    gV = IIf(Left$(DBEngine.Version, 3) = "3.6", "36", "35")
    gF = FreeFile
    Open App.Path & "\expected\d_isamchk" & IIf(gV = "35", "35", "") & ".txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    PartA
    PartB
    Out "== end"
    Close #gF
End Sub
