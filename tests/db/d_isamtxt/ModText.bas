Attribute VB_Name = "ModText"
Option Explicit
' Phase 28 oracle i2: the Text ISAM of Jet 4.0 (DAO 3.6) in detail: type guessing, schema.ini, what it writes.

Private gF As Integer, gDir As String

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

Private Function GetText(ByVal p As String) As String
    Dim f As Integer, s As String
    On Error Resume Next
    f = FreeFile
    Open p For Binary As #f
    If Err.Number Then GetText = "<no file>": Err.Clear: Exit Function
    s = Space$(LOF(f))
    Get #f, , s
    Close #f
    GetText = s
End Function

Private Sub ShowFile(ByVal name As String)
    Dim s As String, a() As String, i As Integer
    s = GetText(gDir & "\" & name)
    Out "  -- file " & name & " (" & Len(s) & " bytes)"
    s = Replace(s, vbCrLf, vbLf)
    a = Split(s, vbLf)
    For i = 0 To UBound(a)
        If i = UBound(a) And a(i) = "" Then Exit For
        Out "  | " & Replace(a(i), vbTab, "<tab>")
    Next
End Sub

Private Sub Fields(ByVal db As DAO.Database, ByVal tn As String)
    Dim t As DAO.TableDef, f As DAO.Field, s As String
    On Error Resume Next
    Set t = db.TableDefs(tn)
    If Err.Number Then Chk "TableDefs(" & tn & ")": Exit Sub
    For Each f In t.Fields
        s = s & " " & f.Name & ":" & f.Type & "/" & f.Size & "/" & f.Attributes
    Next
    Out "  fields of " & tn & ":" & s & " | attrs " & t.Attributes & " updatable " & t.Updatable
    If Err.Number Then Chk "Fields"
End Sub

Private Sub Dump(ByVal db As DAO.Database, ByVal sql As String)
    Dim rs As DAO.Recordset, s As String, i As Integer, n As Long
    On Error Resume Next
    Set rs = db.OpenRecordset(sql, dbOpenDynaset)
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
        If n > 40 Then Exit Do
        rs.MoveNext
        If Err.Number Then Chk "MoveNext": Exit Do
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
    ElseIf Left$(sql, 7) = "CREATE " Or Left$(sql, 5) = "DROP " Then
        Out "  ok " & sql
    Else
        Out "  ok " & sql & " (" & db.RecordsAffected & ")"
    End If
End Sub

Private Sub Tables(ByVal db As DAO.Database)
    Dim t As DAO.TableDef, s As String
    On Error Resume Next
    db.TableDefs.Refresh
    For Each t In db.TableDefs
        s = s & " [" & t.Name & "]"
    Next
    Out "  tables:" & s
    If Err.Number Then Chk "TableDefs"
End Sub

Sub Main()
    Dim db As DAO.Database, src As DAO.Database, rs As DAO.Recordset, s As String, i As Integer
    gDir = App.Path & "\t2"
    On Error Resume Next
    MkDir gDir
    Kill gDir & "\*.*"
    On Error GoTo 0
    gF = FreeFile
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    Open App.Path & "\expected\d_isamtxt.txt" For Output As #gF
    Out "DAO " & DBEngine.Version

    ' -------- guessing (CSV, no schema.ini)
    s = "Int,Big,Dbl,Grp,Dt1,Dt2,Dt3,Bool,Mix,Quot,Empty,Neg,Tm" & vbCrLf
    s = s & "1,3000000000,1.5,""1,5"",2024-01-15,15/1/2024,1/15/2024,True,10,""12"",,-7,10:30:00" & vbCrLf
    s = s & "2,4000000000,2,""2,25"",1999-12-31,31/12/1999,12/31/1999,False,x,""13"",,-8,23:59:59" & vbCrLf
    s = s & "3,5,-0.25,""-3,5"",2000-02-29,29/2/2000,2/29/2000,True,30,abc,,0,00:00:01" & vbCrLf
    PutText gDir & "\g.csv", s
    ' -------- semicolon file with Greek numbers (schema.ini)
    PutText gDir & "\semi.txt", "ID;Name;Amount;Day" & vbCrLf & "1;¢ëöá;12,5;15/1/2024" & vbCrLf & "2;""ÂÞôá; ìå ;"";-3,75;31/12/1999 10:30:00" & vbCrLf & "3;;1.234,5;"
    ' -------- no header, more than 25 rows: the type from the first 25
    s = ""
    For i = 1 To 30
        If i < 28 Then s = s & i & ",n" & i & vbCrLf Else s = s & "x" & i & ",n" & i & vbCrLf
    Next
    PutText gDir & "\nohdr.csv", s
    PutText gDir & "\long.txt", "Memo" & vbCrLf & String$(300, "m") & vbCrLf & "short"
    PutText gDir & "\other.dat", "A,B" & vbCrLf & "1,2"
    PutText gDir & "\sp ace.txt", "A,B" & vbCrLf & "1,2"
    PutText gDir & "\schema.ini", _
        "[semi.txt]" & vbCrLf & "Format=Delimited(;)" & vbCrLf & "ColNameHeader=True" & vbCrLf & "CharacterSet=ANSI" & vbCrLf & _
        "[nohdr.csv]" & vbCrLf & "ColNameHeader=False" & vbCrLf & "Format=CSVDelimited" & vbCrLf & _
        "[n1.txt]" & vbCrLf & "Format=Delimited(;)" & vbCrLf & "ColNameHeader=True" & vbCrLf & "CharacterSet=ANSI" & vbCrLf & _
        "[n2.csv]" & vbCrLf & "Format=CSVDelimited" & vbCrLf & "ColNameHeader=True" & vbCrLf & "DecimalSymbol=." & vbCrLf & "CharacterSet=ANSI" & vbCrLf & _
        "[n3.txt]" & vbCrLf & "Format=FixedLength" & vbCrLf & "ColNameHeader=False" & vbCrLf & "CharacterSet=ANSI" & vbCrLf & _
        "[n4.txt]" & vbCrLf & "Format=TabDelimited" & vbCrLf & "ColNameHeader=False" & vbCrLf & "CharacterSet=ANSI" & vbCrLf & _
        "[e1.txt]" & vbCrLf & "Format=Delimited(;)" & vbCrLf & "ColNameHeader=True" & vbCrLf & "CharacterSet=ANSI" & vbCrLf & _
        "[e2.csv]" & vbCrLf & "Format=CSVDelimited" & vbCrLf & "DecimalSymbol=." & vbCrLf & "ColNameHeader=True" & vbCrLf

    On Error Resume Next
    Set db = DBEngine.OpenDatabase(gDir, False, False, "Text;")
    Chk "OpenDatabase"
    On Error GoTo 0
    Tables db
    Fields db, "g#csv"
    Dump db, "SELECT * FROM [g#csv]"
    Fields db, "semi#txt"
    Dump db, "SELECT * FROM [semi#txt]"
    Fields db, "nohdr#csv"
    Dump db, "SELECT * FROM [nohdr#csv] WHERE F1 IS NULL OR F1 > 24"
    Fields db, "long#txt"
    Dump db, "SELECT Len(Memo) AS L FROM [long#txt]"
    Dump db, "SELECT * FROM [sp ace#txt]"
    Dump db, "SELECT * FROM [other#dat]"
    Dump db, "SELECT * FROM [other.dat]"
    Dump db, "SELECT COUNT(*) AS N, SUM(Int) AS S, MAX(Dt1) AS M FROM [g#csv]"

    ' -------- writing
    Exe db, "CREATE TABLE [n1#txt] (ID LONG, Name TEXT(20), Amount CURRENCY, Born DATETIME, Ok BIT, Rate DOUBLE, Sm SHORT, By BYTE, Sg SINGLE, Mm MEMO)"
    Exe db, "INSERT INTO [n1#txt] VALUES (1, '¢ëöá', 2.5, #2024-01-15 10:30:00#, True, 0.125, 7, 200, 1.5, 'memo')"
    Exe db, "INSERT INTO [n1#txt] VALUES (2, 'Two ""q"";x', -1, #1999-12-31#, False, Null, Null, Null, Null, Null)"
    Exe db, "INSERT INTO [n1#txt] (ID) VALUES (3)"
    ShowFile "n1.txt"
    Fields db, "n1#txt"
    Dump db, "SELECT * FROM [n1#txt]"
    Exe db, "CREATE TABLE [n2#csv] (ID LONG, Name TEXT(20), Amount CURRENCY, Born DATETIME, Ok BIT, Rate DOUBLE)"
    Exe db, "INSERT INTO [n2#csv] VALUES (1, 'One, two', 2.5, #2024-01-15#, True, 1234567.125)"
    ShowFile "n2.csv"
    Dump db, "SELECT * FROM [n2#csv]"
    Exe db, "CREATE TABLE [n3#txt] (ID LONG, Name TEXT(10), Amount CURRENCY, Born DATETIME, Ok BIT)"
    Exe db, "INSERT INTO [n3#txt] VALUES (1, 'Short', 2.5, #2024-01-15#, True)"
    Exe db, "INSERT INTO [n3#txt] VALUES (22, 'Longer than ten', -100, Null, False)"
    ShowFile "n3.txt"
    Dump db, "SELECT * FROM [n3#txt]"
    Exe db, "CREATE TABLE [n4#txt] (A TEXT(5), B LONG)"
    Exe db, "INSERT INTO [n4#txt] VALUES ('x y', 5)"
    ShowFile "n4.txt"
    Exe db, "CREATE TABLE [n5#txt] (A TEXT(5))"
    Exe db, "CREATE TABLE [n1#txt] (A TEXT(5))"
    Exe db, "CREATE TABLE n6 (A TEXT(5))"
    Exe db, "CREATE TABLE [n7.xyz] (A TEXT(5))"
    ShowFile "schema.ini"
    ' appending to a file read with guessed types
    Exe db, "INSERT INTO [semi#txt] (ID, Name, Amount, Day) VALUES (4, 'ÄÝëôá', 7.5, #2020-02-29#)"
    ShowFile "semi.txt"
    On Error Resume Next
    Set rs = db.OpenRecordset("semi#txt", dbOpenTable)
    Chk "table-type semi#txt"
    Set rs = db.OpenRecordset("SELECT * FROM [semi#txt]", dbOpenDynaset)
    rs.AddNew
    rs!ID = 5
    rs!Name = "¸øéëïí"
    rs.Update
    Chk "AddNew 5"
    rs.Close
    Set rs = db.OpenRecordset("SELECT * FROM [semi#txt]", dbOpenSnapshot)
    rs.MoveLast
    Out "  snapshot count " & rs.RecordCount
    rs.Close
    On Error GoTo 0
    Dump db, "SELECT * FROM [semi#txt]"
    Exe db, "DROP TABLE [n4#txt]"
    Out "  n4 exists: " & (Dir(gDir & "\n4.txt") <> "")
    Tables db
    db.Close

    ' -------- export from an .mdb
    On Error Resume Next
    Kill App.Path & "\src2.mdb"
    On Error GoTo 0
    Set src = DBEngine.CreateDatabase(App.Path & "\src2.mdb", dbLangGeneral)
    src.Execute "CREATE TABLE T (ID LONG, Name TEXT(30), Amount CURRENCY, Rate DOUBLE, Born DATETIME, Ok BIT, Notes MEMO, Small SHORT, B BYTE, Sg SINGLE)"
    src.Execute "INSERT INTO T VALUES (1, 'Alpha', 12.5, 0.25, #2024-01-15 10:30:00#, True, 'memo one', 7, 200, 1.5)"
    src.Execute "INSERT INTO T VALUES (2, 'Beta, ""quoted""', -3, 1000000.125, #1999-12-31#, False, Null, -2, 0, -0.5)"
    Exe src, "SELECT * INTO [Text;DATABASE=" & gDir & "].[e1#txt] FROM T"
    ShowFile "e1.txt"
    Exe src, "SELECT * INTO [Text;DATABASE=" & gDir & "].[e2#csv] FROM T"
    ShowFile "e2.csv"
    Exe src, "SELECT * INTO [Text;DATABASE=" & gDir & "].[e3#txt] FROM T"
    ShowFile "e3.txt"
    ShowFile "schema.ini"
    Dump src, "SELECT * FROM [Text;DATABASE=" & gDir & "].[e1#txt]"
    Exe src, "INSERT INTO [Text;DATABASE=" & gDir & "].[e1#txt] SELECT * FROM T WHERE ID = 1"
    Dump src, "SELECT ID, Name FROM [e1#txt] IN '" & gDir & "' 'Text;'"
    src.Close
    Out "== end"
    Close #gF
End Sub
