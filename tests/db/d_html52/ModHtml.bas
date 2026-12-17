Attribute VB_Name = "ModHtml"
Option Explicit
' Phase 52 oracle (DEV-52/html = tests/db/d_html52): the HTML Import / HTML Export ISAMs of Jet 4.0 through DAO 3.6 -
' what Jet writes (byte for byte), what it reads from its own files and from the fixtures fx\*.htm, the refusals.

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
    Out "  updatable " & t.Updatable & ", connect '" & t.Connect & "', source '" & t.SourceTableName & "', attr " & t.Attributes & ", count " & t.RecordCount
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
        s = s & " " & a(i) & "=" & FileLen(d & "\" & a(i))
    Next
    Out "  files:" & s
End Sub

Private Sub KillAll(ByVal d As String)
    On Error Resume Next
    Kill d & "\*.*"
    MkDir d
    Err.Clear
End Sub

' a file, line by line ("  |" ...; a line without its CR LF at the end: <noeol>; a lone CR or LF shown)
Private Sub ShowFile(ByVal p As String)
    Dim f As Integer, b As String, parts() As String, i As Integer
    On Error Resume Next
    If Dir$(p) = "" Then Out "  (no file " & p & ")": Exit Sub
    f = FreeFile
    Open p For Binary Access Read As #f
    b = Space$(LOF(f))
    Get #f, , b
    Close #f
    Out "  file " & Mid$(p, InStrRev(p, "\") + 1) & " " & Len(b) & " bytes"
    If Len(b) = 0 Then Exit Sub
    parts = Split(b, vbCrLf)
    For i = 0 To UBound(parts)
        If i < UBound(parts) Then
            Out "  |" & Replace(Replace(parts(i), vbCr, "<cr>"), vbLf, "<lf>")
        ElseIf parts(i) <> "" Then
            Out "  |" & Replace(Replace(parts(i), vbCr, "<cr>"), vbLf, "<lf>") & "<noeol>"
        End If
    Next
End Sub

Private Sub ReadAll(ByVal file As String, Optional ByVal con As String = "HTML Import;")
    Dim db As DAO.Database, t As DAO.TableDef, names() As String, n As Integer, i As Integer
    Out "-- import " & Mid$(file, InStrRev(file, "\") + 1)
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

Sub Main()
    Dim src As DAO.Database, db As DAO.Database, d As String, i As Integer, fx As String
    gDir = App.Path
    d = gDir & "\h52"
    fx = gDir & "\fx"
    On Error Resume Next
    MkDir gDir & "\expected"
    KillAll d
    Kill gDir & "\src52.mdb"
    On Error GoTo 0
    gF = FreeFile
    Open gDir & "\expected\d_html52.txt" For Output As #gF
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
    src.Execute "CREATE TABLE [My Table] ([First Name] TEXT(10), [Order] LONG)"
    src.Execute "INSERT INTO [My Table] VALUES ('x', 1)"

    Out "== HTML Export by SELECT INTO"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[T.htm] FROM T"
    ShowFile d & "\T.htm"
    ShowFile d & "\schema.ini"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[T2] FROM T"
    Exe src, "SELECT ID, Name INTO [HTML Export;DATABASE=" & d & "].[T3.html] FROM T WHERE ID > 50"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[T.htm] FROM T"
    Exe src, "INSERT INTO [HTML Export;DATABASE=" & d & "].[T.htm] SELECT * FROM T"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[Many.html] FROM Many ORDER BY ID DESC"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[My Table.htm] FROM [My Table]"
    ShowFile d & "\My Table.htm"
    Exe src, "SELECT ID * 2, Name & '!' AS Bang, Amount + 1 INTO [HTML Export;DATABASE=" & d & "].[Q.htm] FROM T WHERE ID < 3"
    ShowFile d & "\Q.htm"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[T.txt] FROM T"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "\nofolder].[T.htm] FROM T"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[One.htm] FROM T WHERE ID = 1"
    ListFiles d
    ShowFile d & "\schema.ini"

    Out "== HTML Export database"
    Set db = Op(d, "HTML Export;")
    If Not db Is Nothing Then
        Tables db
        Exe db, "CREATE TABLE X (A TEXT(10), B LONG)"
        Exe db, "CREATE TABLE [X.htm] (A TEXT(10), B LONG)"
        Exe db, "INSERT INTO [X.htm] VALUES ('a', 1)"
        Exe db, "INSERT INTO X VALUES ('a', 1)"
        Tables db
        ListFiles d
        Dump db, "SELECT * FROM [X.htm]"
        Dump db, "SELECT * FROM [T.htm]"
        Dump db, "SELECT * FROM [T#htm]"
        Exe db, "DROP TABLE [One.htm]"
        Exe db, "DELETE FROM [T.htm]"
        db.Close
    End If
    ListFiles d
    ShowFile d & "\X.htm"

    Out "== HTML Import of the exports"
    ReadAll d & "\T.htm"
    ReadAll d & "\Many.html"
    ReadAll d & "\My Table.htm"
    ReadAll d & "\Q.htm"
    ReadAll d & "\T3.html"
    ReadAll d & "\X.htm"
    Set db = Op(d & "\T.htm", "HTML Import;")
    If Not db Is Nothing Then
        Exe db, "INSERT INTO T (ID) VALUES (9)"
        Exe db, "UPDATE T SET Name = 'x'"
        Exe db, "DELETE FROM T"
        Exe db, "CREATE TABLE Y (A TEXT(10))"
        Exe db, "DROP TABLE T"
        Dump db, "SELECT ID, Name FROM T WHERE ID > 2 ORDER BY ID DESC"
        Dump db, "SELECT COUNT(*) AS N, SUM(Amount) AS S FROM T"
        db.Close
    End If
    Set db = Op(d & "\T2", "HTML Import;")
    Set db = Op(d & "\nothere.htm", "HTML Import;")
    Set db = Op(d, "HTML Import;")
    Set db = Op(gDir & "\src52.mdb", "HTML Import;")
    Dump src, "SELECT * FROM [HTML Import;DATABASE=" & d & "\T.htm].[T] WHERE ID = 2"
    Dump src, "SELECT * FROM [HTML Import;DATABASE=" & d & "\T.htm].[Nope]"
    Exe src, "INSERT INTO T SELECT * FROM [HTML Import;DATABASE=" & d & "\One.htm].[One]"
    Dump src, "SELECT COUNT(*) AS N FROM T"

    Out "== HTML Import of the fixtures"
    ReadAll fx & "\a.htm"
    ReadAll fx & "\b.html"
    ReadAll fx & "\c.htm"
    ReadAll fx & "\d.htm"
    ReadAll fx & "\e.htm"
    ReadAll fx & "\a.htm", "HTML Import;HDR=No"

    Out "== linked"
    LinkTest src, "LH", "HTML Import;DATABASE=" & fx & "\a.htm", "People"
    LinkTest src, "LH2", "HTML Import;DATABASE=" & d & "\T.htm", "T"
    src.Close
    Out "== end"
    Close #gF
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
    Exe src, "INSERT INTO [" & nm & "] SELECT TOP 1 * FROM [" & nm & "]"
    src.TableDefs(nm).RefreshLink
    Chk "RefreshLink"
End Sub
