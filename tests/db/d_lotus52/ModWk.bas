Attribute VB_Name = "ModWk"
Option Explicit
' Phase 52 oracle (DEV-52/lotus = tests/db/d_lotus52): the Lotus 1-2-3 ISAM of Jet 4.0 through DAO 3.6 - the
' worksheets Jet writes (WK1, WK3; byte for byte), what it reads back, the worksheets of Excel 9.0 (fx\x.*), WK4.

Private gF As Integer, gDir As String

Private Sub Out(ByVal s As String)
    Print #gF, Replace(s, gDir, "<dir>")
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
    Case vbString: V = "'" & Replace(Replace(x, vbCr, "<cr>"), vbLf, "<lf>") & "'"
    Case vbBoolean: V = IIf(x, "True", "False")
    Case vbByte, vbInteger, vbLong, vbSingle, vbDouble, vbCurrency, vbDecimal: V = Trim$(Str$(x))
    Case vbArray + vbByte: V = "<bytes " & (UBound(x) + 1) & ">"
    Case Else: V = "<" & TypeName(x) & ">"
    End Select
End Function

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
        s = s & " " & ix.Name
    Next
    If Err.Number Then Chk "Indexes" Else Out "  indexes:" & s
    Out "  updatable " & t.Updatable & ", connect '" & t.Connect & "', source '" & t.SourceTableName & "', attr " & t.Attributes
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
            If Err.Number Then s = s & "!" & Err.Number: Err.Clear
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

Private Sub ListFiles(ByVal d As String)
    Dim s As String, f As String, a() As String, n As Integer, i As Integer, j As Integer, t As String
    ' (sorted: the order of a folder is Windows' own)
    ReDim a(0)
    f = Dir$(d & "\*.*")
    Do While f <> ""
        ReDim Preserve a(n): a(n) = f: n = n + 1
        f = Dir$
    Loop
    For i = 0 To n - 2
        For j = i + 1 To n - 1
            If StrComp(a(j), a(i), vbTextCompare) < 0 Then t = a(i): a(i) = a(j): a(j) = t
        Next
    Next
    For i = 0 To n - 1
        If LCase$(Right$(a(i), 4)) = ".wk3" Then s = s & " " & a(i) Else s = s & " " & a(i) & "=" & FileLen(d & "\" & a(i))
    Next
    Out "  files:" & s
End Sub

Private Sub KillAll(ByVal d As String)
    On Error Resume Next
    Kill d & "\*.*"
    MkDir d
    Err.Clear
End Sub

' a file in hex, 32 bytes a line
Private Sub HexFile(ByVal p As String)
    Dim f As Integer, b() As Byte, i As Long, s As String, n As Long
    If Dir$(p) = "" Then Out "  (no file " & Mid$(p, InStrRev(p, "\") + 1) & ")": Exit Sub
    f = FreeFile
    Open p For Binary Access Read As #f
    n = LOF(f)
    If LCase$(Right$(p, 4)) = ".wk3" Then Out "  hex " & Mid$(p, InStrRev(p, "\") + 1) Else Out "  hex " & Mid$(p, InStrRev(p, "\") + 1) & " " & n & " bytes"
    If n = 0 Then Close #f: Exit Sub
    ReDim b(n - 1)
    Get #f, , b
    Close #f
    If LCase$(Right$(p, 4)) = ".wk3" Then
        ' (a WK3 without its format records 0x13: the ways Jet writes them are not all known)
        Dim o() As Byte, k As Long, ln As Long, j As Long
        ReDim o(n - 1)
        i = 0
        Do While i + 3 < n
            ln = b(i + 2) + 256& * b(i + 3)
            If Not (b(i) = &H13 And b(i + 1) = 0) Then
                For j = 0 To ln + 3
                    If i + j < n Then o(k) = b(i + j): k = k + 1
                Next
            End If
            i = i + 4 + ln
        Loop
        n = k
        Out "  (without the format records: " & n & " bytes)"
        If n = 0 Then Exit Sub
        ReDim Preserve o(n - 1)
        b = o
    End If
    For i = 0 To n - 1
        s = s & Right$("0" & Hex$(b(i)), 2)
        If (i Mod 32) = 31 Or i = n - 1 Then Out "  " & Right$("0000" & Hex$(i - (i Mod 32)), 5) & " " & LCase$(s): s = ""
    Next
End Sub

Private Sub ShowFile(ByVal p As String)
    Dim f As Integer, b As String, parts() As String, i As Integer
    If Dir$(p) = "" Then Out "  (no file " & Mid$(p, InStrRev(p, "\") + 1) & ")": Exit Sub
    f = FreeFile
    Open p For Binary Access Read As #f
    b = Space$(LOF(f))
    Get #f, , b
    Close #f
    Out "  file " & Mid$(p, InStrRev(p, "\") + 1) & " " & Len(b) & " bytes"
    parts = Split(b, vbCrLf)
    For i = 0 To UBound(parts)
        If i < UBound(parts) Or parts(i) <> "" Then Out "  |" & parts(i)
    Next
End Sub

Private Sub ReadAll(ByVal file As String, ByVal con As String)
    Dim db As DAO.Database, t As DAO.TableDef, names() As String, n As Integer, i As Integer
    Out "-- read " & Mid$(file, InStrRev(file, "\") + 1) & " " & con
    Set db = Op(file, con)
    If db Is Nothing Then Exit Sub
    Tables db
    On Error Resume Next
    ReDim names(0)
    For Each t In db.TableDefs
        If (t.Attributes And dbSystemObject) = 0 Then ReDim Preserve names(n): names(n) = t.Name: n = n + 1
    Next
    On Error GoTo 0
    For i = 0 To n - 1
        Fields db, names(i)
        Dump db, "SELECT * FROM [" & names(i) & "]"
    Next
    db.Close
End Sub

Private Sub EditTest(ByVal db As DAO.Database, ByVal sql As String)
    Dim rs As DAO.Recordset
    On Error Resume Next
    Set rs = db.OpenRecordset(sql, dbOpenDynaset)
    If Err.Number Then Chk "open " & sql: Exit Sub
    rs.MoveFirst
    rs.Edit
    Chk "Edit first of " & sql
    rs.Fields(1).Value = "Edited"
    rs.Update
    Chk "Update"
    rs.CancelUpdate
    Err.Clear
    rs.MoveNext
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

Private Sub Lotus(ByVal src As DAO.Database, ByVal kind As String, ByVal ext As String)
    Dim db As DAO.Database, d As String, p As String, sh As String
    Out "== " & kind
    d = gDir & "\w52\" & ext
    KillAll d
    p = d & "\t." & ext
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & p & "].T FROM T"
    ListFiles d
    HexFile p
    ShowFile d & "\t.INI"
    Set db = Op(p, kind & ";")
    If Not db Is Nothing Then
        Tables db
        Fields db, "T"
        Dump db, "SELECT * FROM T"
        If ext = "wk1" Then sh = "t:" Else sh = "A:"
        Fields db, sh
        Dump db, "SELECT * FROM [" & sh & "]"
        Exe db, "INSERT INTO T (ID, Name, Amount) VALUES (7, 'seven', 7.5)"
        Exe db, "UPDATE T SET Name = 'upd' WHERE ID = 2"
        Exe db, "DELETE FROM T WHERE ID = 3"
        Dump db, "SELECT ID, Name, Amount FROM T"
        Exe db, "CREATE TABLE U (A TEXT(10), B LONG, C DATETIME, D CURRENCY, E BIT, F DOUBLE, G MEMO)"
        Exe db, "INSERT INTO U VALUES ('u1', 1, #2020-02-03 04:05:06#, 1.25, True, 0.5, 'm')"
        Exe db, "INSERT INTO U (A) VALUES ('u2')"
        Exe db, "CREATE TABLE T (A TEXT(10))"
        Tables db
        Fields db, "U"
        Dump db, "SELECT * FROM U"
        db.Close
    End If
    ListFiles d
    HexFile p
    ShowFile d & "\t.INI"
    Set db = Op(p, kind & ";")
    If Not db Is Nothing Then
        EditTest db, "SELECT ID, Name FROM T"
        Dump db, "SELECT ID, Name FROM T"
        Exe db, "DROP TABLE U"
        Tables db
        db.Close
    End If
    HexFile p
    Out "-- a new worksheet"
    Set db = Op(d & "\n." & ext, kind & ";")
    If Not db Is Nothing Then Tables db: db.Close
    HexFile d & "\n." & ext
    Set db = Op(d & "\n." & ext, kind & ";")
    If Not db Is Nothing Then
        Tables db
        Exe db, "CREATE TABLE V (A TEXT(5), B DOUBLE)"
        Exe db, "INSERT INTO V VALUES ('v', 2)"
        db.Close
    End If
    HexFile d & "\n." & ext
    ShowFile d & "\n.INI"
    Out "-- more"
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & d & "\m." & ext & "].Many FROM Many"
    HexFile d & "\m." & ext
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & d & "\m." & ext & "].Many FROM Many"
    Exe src, "SELECT ID, Name INTO [" & kind & ";DATABASE=" & d & "\m." & ext & "].Two FROM T WHERE ID < 3"
    Exe src, "INSERT INTO [" & kind & ";DATABASE=" & d & "\m." & ext & "].Two SELECT ID, Name FROM T WHERE ID = 4"
    Dump src, "SELECT * FROM [" & kind & ";DATABASE=" & d & "\m." & ext & "].Two"
    Dump src, "SELECT COUNT(*) AS N, SUM(V) AS S FROM [" & kind & ";DATABASE=" & d & "\m." & ext & "].Many"
    HexFile d & "\m." & ext
    ShowFile d & "\m.INI"
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & d & "].X FROM T"
    Exe src, "SELECT * INTO [" & kind & ";DATABASE=" & d & "\nofolder\x." & ext & "].X FROM T"
    ListFiles d
    LinkTest src, "L" & ext, kind & ";DATABASE=" & p, "T"
End Sub

Private Sub LinkTest(ByVal src As DAO.Database, ByVal nm As String, ByVal con As String, ByVal st As String)
    Dim t As DAO.TableDef
    On Error Resume Next
    Out "  -- link " & nm & " -> " & con & " " & st
    Set t = src.CreateTableDef(nm)
    t.Connect = con
    t.SourceTableName = st
    src.TableDefs.Append t
    Chk "Append link " & nm
    Fields src, nm
    Dump src, "SELECT * FROM [" & nm & "]"
    Exe src, "INSERT INTO [" & nm & "] (ID, Name) VALUES (8, 'linked')"
    Dump src, "SELECT ID, Name FROM [" & nm & "]"
End Sub

Sub Main()
    Dim src As DAO.Database, db As DAO.Database, d As String, i As Integer, fx As String
    gDir = App.Path
    d = gDir & "\w52"
    fx = d & "\fx"
    On Error Resume Next
    MkDir gDir & "\expected"
    MkDir d
    Kill gDir & "\src52.mdb"
    KillAll fx
    On Error GoTo 0
    FileCopy gDir & "\fx\x.wk1", fx & "\x.wk1"      ' (a copy: the test changes it)
    FileCopy gDir & "\fx\x.wk3", fx & "\x.wk3"
    FileCopy gDir & "\fx\x.wk4", fx & "\x.wk4"
    gF = FreeFile
    Open gDir & "\expected\d_lotus52.txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    Set src = DBEngine.CreateDatabase(gDir & "\src52.mdb", dbLangGeneral)
    src.Execute "CREATE TABLE T (ID LONG, Name TEXT(30), Amount CURRENCY, Rate DOUBLE, Born DATETIME, Ok BIT, Notes MEMO, Small SHORT, B BYTE, Sg SINGLE)"
    src.Execute "INSERT INTO T VALUES (1, 'Alpha <b>&amp;</b>', 12.5, 0.25, #2024-01-15 10:30:00#, True, 'memo one', 7, 200, 1.5)"
    src.Execute "INSERT INTO T VALUES (2, 'Beta, ""quoted""', -3, 1000000.125, #1999-12-31#, False, Null, -2, 0, -0.5)"
    src.Execute "INSERT INTO T VALUES (3, Null, Null, Null, Null, False, 'long ' & String(300, 'x'), Null, Null, Null)"
    src.Execute "INSERT INTO T VALUES (4, '  lead and trail  ', 1234567.891, 1E+20, #1899-12-30 14:15:16#, True, 'two' & Chr(13) & Chr(10) & 'lines', 32767, 255, 3.25E-05)"
    src.Execute "INSERT INTO T VALUES (5, '', 0, -0.000012345, #2001-02-03#, True, '', -32768, 1, 123456.7)"
    src.Execute "INSERT INTO T VALUES (6, '" & ChrW(&H395) & ChrW(&H3BB) & ChrW(&H3BB) & ChrW(&H3B7) & ChrW(&H3BD) & ChrW(&H3B9) & ChrW(&H3BA) & ChrW(&H3AC) & " ' & Chr(9) & 'tab', -0.5, 2.5, #12:00:00#, False, 'a''b', 0, 0, 0)"
    src.Execute "CREATE TABLE Many (ID LONG, Name TEXT(40), V DOUBLE)"
    For i = 1 To 30
        src.Execute "INSERT INTO Many VALUES (" & i & ", 'row " & i & "', " & Trim$(Str$(i * 1.5)) & ")"
    Next
    Lotus src, "Lotus WK1", "wk1"
    Lotus src, "Lotus WK3", "wk3"

    Out "== Lotus WK4"
    KillAll d & "\wk4"
    Exe src, "SELECT * INTO [Lotus WK4;DATABASE=" & d & "\wk4\t.wk4].T FROM T"
    Set db = Op(d & "\wk4\t.wk4", "Lotus WK4;")
    Set db = Op(d & "\wk4", "Lotus WK4;")
    ListFiles d & "\wk4"

    Out "== the worksheets of Excel"
    ReadAll fx & "\x.wk1", "Lotus WK1;"
    ReadAll fx & "\x.wk3", "Lotus WK3;"
    ReadAll fx & "\x.wk4", "Lotus WK4;"
    ReadAll fx & "\x.wk1", "Lotus WK3;"
    ReadAll fx & "\x.wk3", "Lotus WK1;"
    ReadAll fx & "\x.wk1", "Lotus WK1;HDR=No"
    Set db = Op(fx & "\x.wk1", "Lotus WK1;")
    If Not db Is Nothing Then
        Exe db, "INSERT INTO Rng (ID, Name) VALUES (5, 'five')"
        Exe db, "UPDATE [Data:] SET Name = 'x' WHERE ID = 1"
        Dump db, "SELECT ID, Name FROM [Data:] WHERE ID > 9"
        Dump db, "SELECT * FROM [Data:A1:C3]"
        Dump db, "SELECT * FROM [Data$]"
        db.Close
    End If
    Dump src, "SELECT * FROM [Lotus WK3;DATABASE=" & fx & "\x.wk3].[Second:]"
    src.Close
    Out "== end"
    Close #gF
End Sub
