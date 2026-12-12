Attribute VB_Name = "ModSec"
Option Explicit
' Phase 39 test d_sec39: the workgroup security of Jet - a workgroup file (fx.mdw) and a secured database (fx.mdb)
' that Jet made (VB6 oracle O3: users A, B; A owns T1 and T2; B may read T1, nothing on T2). The program works on
' copies (wk.mdw, wk.mdb) and starts itself again for what another program sees (the permissions written into the
' file, DefaultUser, a missing workgroup file). VB6 with DAO 3.6, ADO 2.8 and ADOX on Windows 7.
Private f As Integer

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then P "  err " & lbl & ": " & Err.Number & " " & Replace(Err.Description, App.Path, "<path>")
    Err.Clear
End Sub

Private Function PA(ByVal s As String) As String
    PA = App.Path & "\" & s
End Function

' run this program again with an argument; its lines (c_<arg>.txt) into the output
Private Sub Child(ByVal arg As String)
    Dim i As Long, t As Single, s As String, g As Integer
    On Error Resume Next
    Kill PA("c_" & arg & ".txt")
    Err.Clear
    Shell """" & PA(App.EXEName & ".exe") & """ " & arg, vbHide
    E "shell " & arg
    For i = 1 To 400
        If Len(Dir$(PA("c_" & arg & ".end"))) > 0 Then Exit For
        t = Timer
        Do While Timer - t < 0.05 And Timer >= t
            DoEvents
        Loop
    Next
    g = FreeFile
    Open PA("c_" & arg & ".txt") For Input As #g
    Do While Not EOF(g)
        Line Input #g, s
        P s
    Loop
    Close #g
    Kill PA("c_" & arg & ".end")
    E "child " & arg
End Sub

Private Sub ListAccounts(ws As Workspace)
    Dim u As User, g As Group, s As String, x As Object
    On Error Resume Next
    P "users " & ws.Users.Count
    For Each u In ws.Users
        s = "  user " & u.Name & " groups"
        For Each x In u.Groups: s = s & " " & x.Name: Next
        P s
    Next
    P "groups " & ws.Groups.Count
    For Each g In ws.Groups
        s = "  group " & g.Name & " users"
        For Each x In g.Users: s = s & " " & x.Name: Next
        P s
    Next
    E "list"
End Sub

Private Sub Perm(db As Database, ByVal cont As String, ByVal doc As String, ByVal who As String)
    Dim d As Object
    On Error Resume Next
    If doc = "" Then Set d = db.Containers(cont) Else Set d = db.Containers(cont).Documents(doc)
    d.UserName = who
    P "  perm " & cont & "/" & doc & " " & who & " = " & d.Permissions & " all " & d.AllPermissions & " owner " & d.Owner
    E "perm " & cont & "/" & doc & " " & who
End Sub

Private Sub ReadT(db As Database, ByVal sql As String)
    Dim rs As DAO.Recordset
    On Error Resume Next
    Set rs = db.OpenRecordset(sql)
    E "read " & sql
    If Not rs Is Nothing Then P "  read " & sql & ": " & rs(0): rs.Close
End Sub

Private Sub Exe(db As Database, ByVal sql As String)
    Dim n As Long
    On Error Resume Next
    db.Execute sql
    n = Err.Number
    E "exec " & sql
    If n = 0 Then P "  exec ok " & sql
End Sub

' ---------------------------------------------------------------- what another program sees
Private Sub AsChild(ByVal arg As String)
    Dim ws As Workspace, db As Database
    On Error Resume Next
    Select Case arg
    Case "b"                                    ' the permissions A set, as B and C
        DBEngine.SystemDB = PA("wk.mdw")
        Set ws = DBEngine.CreateWorkspace("b", "B", "")
        E "ws B"
        Set db = ws.OpenDatabase(PA("wk.mdb"))
        E "open as B"
        P "child b user " & ws.UserName
        ReadT db, "T1"
        ReadT db, "SELECT ID FROM T2"
        Exe db, "INSERT INTO T1 VALUES (5, 'five')"
        Perm db, "Tables", "T2", "B"
        db.Close
        Set ws = DBEngine.CreateWorkspace("c", "C", "c")
        E "ws C"
        Set db = ws.OpenDatabase(PA("wk.mdb"))
        E "open as C"
        Exe db, "INSERT INTO T1 VALUES (6, 'six')"
        ReadT db, "SELECT COUNT(*) FROM T1"
        Exe db, "DELETE FROM T1"
        db.Close
    Case "d"                                    ' DefaultUser, DefaultPassword
        DBEngine.SystemDB = PA("wk.mdw")
        DBEngine.DefaultUser = "B"
        DBEngine.DefaultPassword = ""
        Set ws = DBEngine.Workspaces(0)
        E "ws0 B"
        P "child d user " & ws.UserName
        Set db = OpenDatabase(PA("wk.mdb"))
        E "open default B"
        ReadT db, "T1"
        Exe db, "UPDATE T1 SET S = 'x'"
        db.Close
    Case "p"                                    ' a wrong DefaultPassword
        DBEngine.SystemDB = PA("wk.mdw")
        DBEngine.DefaultUser = "C"
        DBEngine.DefaultPassword = "wrong"
        Set ws = DBEngine.Workspaces(0)
        E "ws0 C wrong"
        P "child p ws " & (ws Is Nothing)
    Case "m"                                    ' no workgroup file
        DBEngine.SystemDB = PA("missing.mdw")
        Set ws = DBEngine.Workspaces(0)
        E "ws0 missing"
        P "child m user " & ws.UserName
        Set ws = DBEngine.CreateWorkspace("m", "admin", "")
        E "ws missing"
        Set db = ws.OpenDatabase(PA("wk.mdb"))
        E "open missing"
        ReadT db, "T1"
        db.Close
    End Select
End Sub

' ---------------------------------------------------------------- ADO and ADOX
Private Sub AdoOpen(cn As ADODB.Connection, ByVal user As String, ByVal pw As String, ByVal mdw As String)
    On Error Resume Next
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & PA("wk.mdb") & ";Jet OLEDB:System database=" & PA(mdw) & ";User ID=" & user & ";Password=" & pw
    E "ado open " & user
    If Err.Number = 0 And cn.State = 1 Then P "  ado open " & user & " ok"
End Sub

Private Sub AdoClose(cn As ADODB.Connection)
    On Error Resume Next
    If cn.State = 1 Then cn.Close
    Err.Clear
End Sub

Private Sub AdoRead(cn As ADODB.Connection, ByVal sql As String)
    Dim rs As New ADODB.Recordset
    On Error Resume Next
    rs.Open sql, cn, adOpenKeyset, adLockOptimistic
    E "ado read " & sql
    If rs.State = 1 Then P "  ado read " & sql & ": " & rs(0): rs.Close
End Sub

Private Sub AdoExec(cn As ADODB.Connection, ByVal sql As String)
    Dim n As Long
    On Error Resume Next
    cn.Execute sql
    n = Err.Number
    E "ado exec " & sql
    If n = 0 Then P "  ado exec ok " & sql
End Sub

Private Sub XPerm(cat As ADOX.Catalog, ByVal who As String, ByVal obj As Variant, ByVal typ As Long, ByVal grp As Boolean)
    On Error Resume Next
    If grp Then
        P "  getperm " & who & " " & obj & " " & typ & " = " & cat.Groups(who).GetPermissions(obj, typ)
    Else
        P "  getperm " & who & " " & obj & " " & typ & " = " & cat.Users(who).GetPermissions(obj, typ)
    End If
    E "getperm " & who & " " & obj
End Sub

Private Sub AdoPart()
    Dim cn As New ADODB.Connection, cn2 As ADODB.Connection, cat As New ADOX.Catalog, x As Object, s As String
    Dim ws As Workspace, db As Database
    On Error Resume Next
    P "ado"
    Set cn2 = New ADODB.Connection: AdoOpen cn2, "B", "bad", "wk.mdw"
    Set cn2 = New ADODB.Connection: AdoOpen cn2, "Nobody", "", "wk.mdw"
    Set cn2 = New ADODB.Connection: AdoOpen cn2, "admin", "", "none.mdw"
    AdoRead cn2, "SELECT ID FROM T1"
    AdoClose cn2
    Set cn2 = New ADODB.Connection: AdoOpen cn2, "B", "", "wk.mdw"
    AdoRead cn2, "T1"
    AdoRead cn2, "SELECT ID FROM T2"
    AdoExec cn2, "UPDATE T1 SET S = 'y'"
    AdoExec cn2, "INSERT INTO T1 VALUES (7, 'seven')"
    AdoClose cn2
    AdoOpen cn, "admin", "", "wk.mdw"
    Set cat.ActiveConnection = cn
    E "catalog"
    s = "adox users " & cat.Users.Count & ":"
    For Each x In cat.Users: s = s & " " & x.Name: Next
    P s
    s = "adox groups " & cat.Groups.Count & ":"
    For Each x In cat.Groups: s = s & " " & x.Name: Next
    P s
    s = "adox B groups:"
    For Each x In cat.Users("B").Groups: s = s & " " & x.Name: Next
    P s
    s = "adox Users users:"
    For Each x In cat.Groups("Users").Users: s = s & " " & x.Name: Next
    P s
    cat.Users.Append "D", "dpw"
    E "append D"
    cat.Users.Append "D", "dpw"
    E "append D again"
    cat.Groups.Append "G2"
    E "append G2"
    cat.Users("D").Groups.Append "G2"
    E "D to G2"
    cat.Users("D").ChangePassword "dpw", "x"
    E "D password"
    s = "adox D groups:"
    For Each x In cat.Users("D").Groups: s = s & " " & x.Name: Next
    P s
    XPerm cat, "A", "T1", 1, False
    XPerm cat, "B", "T1", 1, False
    XPerm cat, "B", "T2", 1, False
    XPerm cat, "D", "T1", 1, False
    XPerm cat, "Users", "T1", 1, True
    XPerm cat, "Admins", "T1", 1, True
    XPerm cat, "Users", "", 3, True
    XPerm cat, "Users", Null, 1, True
    cat.Users("D").SetPermissions "T1", 1, 1, &H80000000        ' adAccessGrant adRightRead
    E "set grant"
    XPerm cat, "D", "T1", 1, False
    cat.Users("D").SetPermissions "T1", 1, 1, &H8000&           ' + adRightInsert
    E "set grant 2"
    XPerm cat, "D", "T1", 1, False
    cat.Users("D").SetPermissions "T1", 1, 3, &H8000&           ' adAccessDeny adRightInsert
    E "set deny"
    XPerm cat, "D", "T1", 1, False
    cat.Users("D").SetPermissions "T1", 1, 2, &H40000000 Or &H80000000   ' adAccessSet read + update
    E "set set"
    XPerm cat, "D", "T1", 1, False
    cat.Groups("G2").SetPermissions "T2", 1, 2, &H80000000
    E "set G2"
    XPerm cat, "G2", "T2", 1, True
    cat.Users("D").SetPermissions "T1", 1, 4, 0                  ' adAccessRevoke
    E "set revoke"
    XPerm cat, "D", "T1", 1, False
    cat.Users.Append "E2", ""
    E "append E2"
    s = "adox users " & cat.Users.Count & ":"
    For Each x In cat.Users: s = s & " " & x.Name: Next
    P s
    cat.Users.Delete "E2"
    E "delete E2"
    cat.Users.Delete "E2"
    E "delete E2 again"
    s = "adox users " & cat.Users.Count & ":"
    For Each x In cat.Users: s = s & " " & x.Name: Next
    P s
    cn.Close
End Sub

Sub Main()
    Dim ws As Workspace, ws2 As Workspace, db As Database, u As User, arg As String
    arg = LCase$(Trim$(Command$))
    f = FreeFile
    If arg <> "" Then
        Open PA("c_" & arg & ".txt") For Output As #f
        AsChild arg
        Close #f
        Open PA("c_" & arg & ".end") For Output As #f
        Close #f
        Exit Sub
    End If
    Open PA("expected\d_sec39.txt") For Output As #f
    On Error Resume Next
    FileCopy PA("fx.mdw"), PA("wk.mdw")
    FileCopy PA("fx.mdb"), PA("wk.mdb")
    E "copy"
    DBEngine.SystemDB = PA("wk.mdw")
    Set ws = DBEngine.Workspaces(0)
    E "ws0"
    P "user " & ws.UserName
    Set u = ws.CreateUser("C", "5678", "c")
    ws.Users.Append u
    E "append C"
    ws.Groups.Append ws.CreateGroup("G1", "9999")
    E "append G1"
    ws.Users("C").Groups.Append ws.Users("C").CreateGroup("G1")
    E "C to G1"
    ListAccounts ws
    Set ws2 = DBEngine.CreateWorkspace("bad", "C", "x")
    E "ws C wrong"
    ' A, the owner, gives B read on T2 and C read + insert on T1, and makes B the owner of T2
    Set ws2 = DBEngine.CreateWorkspace("a", "A", "")
    E "ws A"
    Set db = ws2.OpenDatabase(PA("wk.mdb"))
    E "open as A"
    Perm db, "Tables", "T1", "A"
    Perm db, "Tables", "T1", "B"
    Perm db, "Tables", "T1", "Users"
    Perm db, "Tables", "T2", "B"
    Perm db, "Databases", "MSysDb", "Users"
    db.Containers("Tables").Documents("T2").UserName = "B"
    db.Containers("Tables").Documents("T2").Permissions = dbSecRetrieveData
    db.Containers("Tables").Documents("T1").UserName = "C"
    db.Containers("Tables").Documents("T1").Permissions = dbSecRetrieveData Or dbSecInsertData
    db.Containers("Tables").Documents("T2").Owner = "B"
    E "set"
    Perm db, "Tables", "T2", "B"
    Perm db, "Tables", "T1", "C"
    db.Close
    ws2.Close
    Child "b"
    Child "d"
    Child "p"
    Child "m"
    AdoPart
    Close #f
End Sub
