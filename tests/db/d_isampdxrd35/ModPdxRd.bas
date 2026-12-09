Attribute VB_Name = "ModPdxRd"
Option Explicit
' Phase 28 oracle i9: Paradox files read by Jet (Jet's of i8: j4 j5; made by pxgen.py with every type: c4 c5),
' Greek text written, keyed tables of Jet 3.5.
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

Private Sub ReadAll(ByVal kind As String, ByVal d As String)
    Dim db As DAO.Database, t As DAO.TableDef, nm() As String, n As Integer, i As Integer, j As Integer, x As String
    Out "== " & kind & " " & d
    Set db = Op(d, kind & ";")
    If db Is Nothing Then Exit Sub
    On Error Resume Next
    db.TableDefs.Refresh
    ReDim nm(0)
    For Each t In db.TableDefs
        If (t.Attributes And dbSystemObject) = 0 Then ReDim Preserve nm(n): nm(n) = t.Name: n = n + 1
    Next
    On Error GoTo 0
    For i = 0 To n - 2
        For j = i + 1 To n - 1
            If UCase$(nm(j)) < UCase$(nm(i)) Then x = nm(i): nm(i) = nm(j): nm(j) = x
        Next
    Next
    For i = 0 To n - 1
        Fields db, nm(i)
        Dump db, "SELECT * FROM [" & nm(i) & "]"
    Next
    db.Close
End Sub

Private Sub KeyTest(ByVal kind As String, ByVal d As String)
    Dim db As DAO.Database
    Out "== keyed " & kind
    KillAll d
    Set db = Op(d, kind & ";")
    If db Is Nothing Then Exit Sub
    Exe db, "CREATE TABLE K (ID LONG, Name TEXT(20), CONSTRAINT PrimaryKey PRIMARY KEY (ID))"
    Exe db, "INSERT INTO K VALUES (3, 'C')"
    Exe db, "INSERT INTO K VALUES (1, 'A')"
    Exe db, "INSERT INTO K VALUES (2, 'B')"
    Exe db, "INSERT INTO K VALUES (2, 'dup')"
    Tables db
    Fields db, "K"
    Dump db, "SELECT * FROM K"
    Exe db, "UPDATE K SET Name = 'B2' WHERE ID = 2"
    Exe db, "DELETE FROM K WHERE ID = 1"
    Dump db, "SELECT * FROM K"
    EditTest db, "SELECT ID, Name FROM K"
    Dump db, "SELECT * FROM K"
    db.Close
End Sub

Sub Main()
    Dim src As DAO.Database, k As Variant
    gV = IIf(Left$(DBEngine.Version, 3) = "3.6", "36", "35")
    gDir = App.Path & "\out" & gV
    On Error Resume Next
    MkDir gDir
    Kill gDir & "\src.mdb"
    On Error GoTo 0
    gF = FreeFile
    Open App.Path & "\expected\d_isampdxrd35.txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    Set src = DBEngine.CreateDatabase(gDir & "\src.mdb", dbLangGeneral)
    src.Execute "CREATE TABLE G (ID LONG, Name TEXT(30), Notes MEMO)"
    src.Execute "INSERT INTO G VALUES (1, 'Ελληνικά άλφα', 'Ελληνικό σημείωμα')"
    src.Execute "INSERT INTO G VALUES (2, 'ascii', 'long memo ' & String(100, 'λ'))"
    For Each k In Array("4", "5")
        Out "== Greek Paradox " & k & ".x"
        KillAll gDir & "\g" & k
        Exe src, "SELECT * INTO [Paradox " & k & ".x;DATABASE=" & gDir & "\g" & k & "].G FROM G"
        Dump src, "SELECT * FROM [Paradox " & k & ".x;DATABASE=" & gDir & "\g" & k & "].G"
    Next
    If gV = "35" Then KeyTest "Paradox 5.x", gDir & "\k5": KeyTest "Paradox 4.x", gDir & "\k4"
    ReadAll "Paradox 4.x", App.Path & "\j4"
    ReadAll "Paradox 5.x", App.Path & "\j5"
    ReadAll "Paradox 4.x", App.Path & "\c4"
    ReadAll "Paradox 5.x", App.Path & "\c5"
    ReadAll "Paradox 5.x", App.Path & "\out35\k5"
    ReadAll "Paradox 4.x", App.Path & "\out35\k4"
    src.Close
    Out "== end"
    Close #gF
End Sub
