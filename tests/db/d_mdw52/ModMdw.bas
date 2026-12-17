Attribute VB_Name = "ModMdw"
Option Explicit
' Phase 52 oracle (DEV-52/mdw = tests/db/d_mdw52): a new workgroup information file - ADOX "Jet OLEDB:Create System
' Database", then DAO / ADO / ADOX with it: the accounts Jet makes (admin, Admins, Users), logins, users and groups
' kept in it, a database secured by it. "d_mdw52.exe use": the workgroup files are not made, the ones there are used
' (another program made them: the files of LinBASIC Studio read by Jet).

Private gF As Integer, gDir As String

Private Sub Out(ByVal s As String)
    Print #gF, Replace(s, gDir, "<dir>")
End Sub

Private Sub E(ByVal what As String)
    If Err.Number Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok " & what
    End If
End Sub

Private Function PA(ByVal s As String) As String
    PA = gDir & "\m52\" & s
End Function

Private Sub MkSys(ByVal nm As String, ByVal extra As String)
    Dim cat As New ADOX.Catalog
    On Error Resume Next
    cat.Create "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & PA(nm) & extra & ";Jet OLEDB:Create System Database=True"
    If Err.Number Then
        Out "  ! create " & nm & extra & ": " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
        Err.Clear
    Else
        Out "  ok create " & nm & extra & " (" & (FileLen(PA(nm)) > 0) & ")"
    End If
    Set cat.ActiveConnection = Nothing
    Set cat = Nothing
End Sub

Private Sub ListAccounts(ByVal ws As DAO.Workspace)
    Dim u As DAO.User, g As DAO.Group, s As String, x As Object
    On Error Resume Next
    s = ""
    For Each u In ws.Users
        s = s & " " & u.Name & "("
        For Each x In u.Groups: s = s & x.Name & ",": Next
        s = s & ")"
    Next
    Out "  users " & ws.Users.Count & ":" & s
    s = ""
    For Each g In ws.Groups
        s = s & " " & g.Name & "("
        For Each x In g.Users: s = s & x.Name & ",": Next
        s = s & ")"
    Next
    Out "  groups " & ws.Groups.Count & ":" & s
    E "list"
End Sub

Private Function Login(ByVal nm As String, ByVal user As String, ByVal pw As String) As DAO.Workspace
    On Error Resume Next
    Set Login = DBEngine.CreateWorkspace(nm, user, pw)
    If Err.Number Then
        Out "  ! login " & user & "/" & pw & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok login " & user & " -> " & Login.UserName
    End If
End Function

Private Sub Tables(ByVal db As DAO.Database)
    Dim t As DAO.TableDef, q As DAO.QueryDef, s As String
    On Error Resume Next
    For Each t In db.TableDefs
        s = s & " " & t.Name
    Next
    Out "  tables:" & s
    s = ""
    For Each q In db.QueryDefs
        s = s & " " & q.Name
    Next
    Out "  queries:" & s
    E "tables"
End Sub

Sub Main()
    Dim ws As DAO.Workspace, ws2 As DAO.Workspace, db As DAO.Database, u As DAO.User, g As DAO.Group, use As Boolean
    Dim cn As ADODB.Connection, cat As ADOX.Catalog, x As Object, s As String, rs As DAO.Recordset, i As Integer
    gDir = App.Path
    use = (LCase$(Trim$(Command$)) = "use")
    On Error Resume Next
    MkDir gDir & "\expected"
    MkDir PA("")
    If Not use Then Kill PA("*.mdw")
    Kill PA("*.mdb")
    Kill PA("*.ldb")
    On Error GoTo 0
    gF = FreeFile
    Open gDir & "\expected\d_mdw52.txt" For Output As #gF
    Out "== ADOX Create System Database"
    If Not use Then
        MkSys "w.mdw", ""
        MkSys "w.mdw", ""
        MkSys "w4.mdw", ";Jet OLEDB:Engine Type=4"
        MkSys "w3.mdw", ";Jet OLEDB:Engine Type=3"
        MkSys "w5.mdw", ";Jet OLEDB:Engine Type=5"
        MkSys "nofolder\w.mdw", ""
    End If
    Out "  files: w " & (Dir$(PA("w.mdw")) <> "") & ", w4 " & (Dir$(PA("w4.mdw")) <> "") & ", w3 " & (Dir$(PA("w3.mdw")) <> "") & ", w5 " & (Dir$(PA("w5.mdw")) <> "")
    DBEngine.SystemDB = PA("w.mdw")
    Out "DAO " & DBEngine.Version

    Out "== the file as a database"
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(PA("w.mdw"))
    E "open w.mdw"
    Out "  version " & db.Version
    Tables db
    db.Close
    On Error GoTo 0

    Out "== DAO with the new workgroup"
    Out "  SystemDB " & Replace(DBEngine.SystemDB, gDir, "<dir>")
    Set ws = Login("a", "Admin", "")
    Set ws2 = Login("b", "admin", "x")
    Set ws2 = Login("c", "Nobody", "")
    ListAccounts ws
    On Error Resume Next
    Set u = ws.CreateUser("Ann", "ann1234", "pw")
    ws.Users.Append u
    E "append Ann"
    Set g = ws.CreateGroup("Sales", "sales99")
    ws.Groups.Append g
    E "append Sales"
    ws.Users("Ann").Groups.Append ws.Users("Ann").CreateGroup("Sales")
    E "Ann in Sales"
    ws.Users("Ann").Groups.Append ws.Users("Ann").CreateGroup("Users")
    E "Ann in Users"
    ws.Users.Append ws.CreateUser("Ann", "other", "")
    E "Ann again"
    ws.Groups.Append ws.CreateGroup("Users", "x")
    E "Users again"
    ws.Users("admin").Groups.Delete "Users"
    E "admin out of Users"
    ws.Users("admin").Groups.Append ws.Users("admin").CreateGroup("Users")
    E "admin in Users"
    ws.Groups.Delete "Admins"
    E "delete Admins"
    ws.Users.Delete "admin"
    E "delete admin"
    On Error GoTo 0
    ListAccounts ws
    Set ws2 = Login("d", "Ann", "pw")
    If Not ws2 Is Nothing Then ListAccounts ws2: ws2.Close
    Set ws2 = Login("e", "Ann", "")

    Out "== a database of the workgroup"
    On Error Resume Next
    Set db = ws.CreateDatabase(PA("s.mdb"), dbLangGeneral)
    E "CreateDatabase"
    db.Execute "CREATE TABLE T (ID LONG, Name TEXT(20))", dbFailOnError
    db.Execute "INSERT INTO T VALUES (1, 'one')", dbFailOnError
    E "table T"
    db.Close
    On Error GoTo 0
    Set ws2 = Login("f", "Ann", "pw")
    If Not ws2 Is Nothing Then
        On Error Resume Next
        Set db = ws2.OpenDatabase(PA("s.mdb"))
        E "Ann opens s.mdb"
        Set rs = db.OpenRecordset("SELECT * FROM T")
        E "Ann reads T"
        Out "  T: " & rs!ID & " " & rs!Name
        rs.Close
        db.Execute "INSERT INTO T VALUES (2, 'two')", dbFailOnError
        E "Ann inserts"
        db.Execute "CREATE TABLE U (A LONG)", dbFailOnError
        E "Ann creates U"
        db.Close
        ws2.Close
        On Error GoTo 0
    End If
    ws.Close

    Out "== ADO and ADOX"
    Set cn = New ADODB.Connection
    On Error Resume Next
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & PA("s.mdb") & ";Jet OLEDB:System database=" & PA("w.mdw") & ";User ID=Ann;Password=pw"
    E "ADO as Ann"
    cn.Close
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & PA("s.mdb") & ";Jet OLEDB:System database=" & PA("w.mdw") & ";User ID=Ann;Password=no"
    Out "  ADO bad password: " & Err.Number & " " & Err.Description
    Err.Clear
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & PA("s.mdb") & ";Jet OLEDB:System database=" & PA("w.mdw") & ";User ID=Admin;Password="
    E "ADO as Admin"
    Set cat = New ADOX.Catalog
    Set cat.ActiveConnection = cn
    s = ""
    For Each x In cat.Users: s = s & " " & x.Name: Next
    Out "  ADOX users:" & s
    s = ""
    For Each x In cat.Groups: s = s & " " & x.Name: Next
    Out "  ADOX groups:" & s
    cat.Users.Append "Bob", "bobpw"
    E "ADOX append Bob"
    cat.Groups.Append "Team"
    E "ADOX append Team"
    cat.Users("Bob").Groups.Append "Team"
    E "Bob in Team"
    s = ""
    For Each x In cat.Users("Bob").Groups: s = s & " " & x.Name: Next
    Out "  Bob's groups:" & s
    cn.Close
    Set cat = Nothing
    On Error GoTo 0

    Out "== the other files"
    For i = 0 To 1
        If i = 0 Then s = "w4.mdw" Else s = "w5.mdw"
        On Error Resume Next
        cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & PA("s.mdb") & ";Jet OLEDB:System database=" & PA(s) & ";User ID=Admin;Password="
        E "ADO as Admin of " & s
        Set cat = New ADOX.Catalog
        Set cat.ActiveConnection = cn
        Out "  users of " & s & ": " & cat.Users.Count & ", groups " & cat.Groups.Count
        cn.Close
        Set cat = Nothing
        On Error GoTo 0
    Next
    Out "== end"
    Close #gF
End Sub
