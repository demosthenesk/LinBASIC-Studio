Attribute VB_Name = "ModIsam52"
Option Explicit
' Phase 52 oracle (DEV-52/isam = tests/db/d_isam52): Paradox 7.x (Jet 4.0 without the Borland Database Engine), the
' formats Jet does not have, and the ISAMs of the phase through ADO (Jet OLEDB "Extended Properties").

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
    Case vbString: V = "'" & x & "'"
    Case vbBoolean: V = IIf(x, "True", "False")
    Case Else: V = Trim$(Str$(x))
    End Select
End Function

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

Private Sub Op(ByVal path As String, ByVal con As String)
    Dim db As DAO.Database
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path, False, False, con)
    If Err.Number Then
        Out "  ! OpenDatabase '" & path & "' " & con & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok OpenDatabase '" & path & "' " & con & " connect '" & db.Connect & "' updatable " & db.Updatable
        db.Close
    End If
End Sub

Private Sub DumpRs(ByVal rs As ADODB.Recordset)
    Dim s As String, i As Integer
    On Error Resume Next
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & ":" & rs.Fields(i).Type
    Next
    Out "   fields" & s
    Do While Not rs.EOF
        s = ""
        For i = 0 To rs.Fields.Count - 1
            If i Then s = s & "|"
            s = s & V(rs.Fields(i).Value)
        Next
        Out "    " & s
        rs.MoveNext
    Loop
    Chk "read"
End Sub

Private Function AdoOpen(ByVal cn As ADODB.Connection, ByVal ds As String, ByVal ext As String) As Boolean
    On Error Resume Next
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & ds & ";Extended Properties=""" & ext & """"
    If Err.Number Then
        Out "  ! Open " & ext & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        AdoOpen = True
    End If
End Function

Private Sub AdoTest(ByVal ds As String, ByVal ext As String, ByVal sql As String)
    Dim cn As New ADODB.Connection, rs As ADODB.Recordset
    Out "-- ADO " & ext & " " & ds & ": " & sql
    If Not AdoOpen(cn, ds, ext) Then Exit Sub
    On Error Resume Next
    Set rs = cn.Execute(sql)
    If Err.Number Then
        Out "  ! " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        DumpRs rs
        rs.Close
    End If
    cn.Close
End Sub

Private Sub AdoExec(ByVal ds As String, ByVal ext As String, ByVal sql As String)
    Dim cn As New ADODB.Connection, n As Long
    Out "-- ADO " & ext & " " & ds & ": " & sql
    If Not AdoOpen(cn, ds, ext) Then Exit Sub
    On Error Resume Next
    cn.Execute sql, n
    If Err.Number Then
        Out "  ! " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok (" & n & ")"
    End If
    cn.Close
End Sub

Sub Main()
    Dim src As DAO.Database, d As String, t As DAO.TableDef
    gDir = App.Path
    d = gDir & "\i52"
    On Error Resume Next
    MkDir gDir & "\expected"
    MkDir d
    Kill d & "\p7\*.*"
    Kill d & "\*.*"
    MkDir d & "\p7"
    Kill gDir & "\src52.mdb"
    On Error GoTo 0
    gF = FreeFile
    Open gDir & "\expected\d_isam52.txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    Set src = DBEngine.CreateDatabase(gDir & "\src52.mdb", dbLangGeneral)
    src.Execute "CREATE TABLE T (ID LONG, Name TEXT(20), Amount CURRENCY, Born DATETIME)"
    src.Execute "INSERT INTO T VALUES (1, 'one', 1.5, #2020-01-02#)"
    src.Execute "INSERT INTO T VALUES (2, 'two', -2, #2021-03-04 05:06:07#)"

    Out "== Paradox 7.x"
    Op d & "\p7", "Paradox 7.x;"
    Op d & "\p7\x.db", "Paradox 7.x;"
    Op d & "\nofolder", "Paradox 7.x;"
    Exe src, "SELECT * INTO [Paradox 7.x;DATABASE=" & d & "\p7].P FROM T"
    Exe src, "INSERT INTO [Paradox 7.x;DATABASE=" & d & "\p7].P SELECT * FROM T"
    Exe src, "SELECT * INTO P IN '' [Paradox 7.x;DATABASE=" & d & "\p7] FROM T"
    On Error Resume Next
    Set t = src.CreateTableDef("LP7")
    t.Connect = "Paradox 7.x;DATABASE=" & d & "\p7"
    t.SourceTableName = "P"
    src.TableDefs.Append t
    Chk "Append link LP7"
    On Error GoTo 0

    Out "== the formats Jet does not have"
    Op d, "Paradox 8.x;"
    Op d, "Lotus WKS;"
    Op d, "HTML;"
    Op d, "Lotus WK5;"
    Op d, "Excel 2000;"
    Exe src, "SELECT * INTO [HTML;DATABASE=" & d & "].[X.htm] FROM T"

    Out "== ADO"
    Exe src, "SELECT * INTO [HTML Export;DATABASE=" & d & "].[A.htm] FROM T"
    Exe src, "SELECT * INTO [Lotus WK1;DATABASE=" & d & "\a.wk1].A FROM T"
    Exe src, "SELECT * INTO [Lotus WK3;DATABASE=" & d & "\a.wk3].A FROM T"
    src.Close
    AdoTest d & "\A.htm", "HTML Import;", "SELECT * FROM [A]"
    AdoTest d & "\A.htm", "HTML Import;HDR=No;", "SELECT * FROM [A]"
    AdoTest d & "\a.wk1", "Lotus WK1;", "SELECT * FROM A"
    AdoTest d & "\a.wk3", "Lotus WK3;", "SELECT * FROM A"
    AdoExec d & "\a.wk1", "Lotus WK1;", "INSERT INTO A (ID, Name) VALUES (3, 'three')"
    AdoExec d & "\a.wk1", "Lotus WK1;", "UPDATE A SET Name = 'x'"
    AdoExec d & "\a.wk1", "Lotus WK1;", "DELETE FROM A"
    AdoTest d & "\a.wk1", "Lotus WK1;", "SELECT ID, Name FROM A"
    AdoExec d & "\A.htm", "HTML Import;", "INSERT INTO A (ID) VALUES (3)"
    AdoExec d, "HTML Export;", "SELECT * INTO [B.htm] FROM [MS Access;DATABASE=" & gDir & "\src52.mdb].T"
    AdoTest d & "\B.htm", "HTML Import;", "SELECT * FROM [B]"
    AdoTest d & "\p7", "Paradox 7.x;", "SELECT * FROM P"
    AdoTest d & "\a.wk4", "Lotus WK4;", "SELECT * FROM A"
    Out "== end"
    Close #gF
End Sub
