Attribute VB_Name = "ModLock"
Option Explicit
' Phase 27: one .mdb used by two programs at the same time (this program twice: A, and B started by A with
' Command$ = "B"; they take turns through files in sync\). The .ldb file, Exclusive / ReadOnly opens, the locks of
' Jet (pessimistic / optimistic, pages, AddNew, transactions, Execute, dbDenyWrite / dbDenyRead, DDL on a table in
' use, another Workspace of the same program), the changes of the other program as a dynaset sees them, ADO.
' Every change is settled (Idle dbRefreshCache and a pause: Jet 4 writes and frees its locks a moment later).
' The name of the computer is written as <pc>, the folder of the program as <dir>.

Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Private Declare Function GetComputerName Lib "kernel32" Alias "GetComputerNameA" (ByVal buf As String, n As Long) As Long

Private gPc As String, gDir As String, gF As Integer, gP As String
Private dbA As DAO.Database, rsA As DAO.Recordset, rsT As DAO.Recordset
Private dbB As DAO.Database, rsB As DAO.Recordset

Private Function M(ByVal s As String) As String
    If Len(gPc) Then s = Replace(s, gPc, "<pc>")
    M = Replace(s, App.Path, "<dir>")
End Function

Private Sub Out(ByVal s As String)
    Print #gF, M(s)
End Sub

Private Sub Chk(ByVal what As String)
    If Err.Number <> 0 Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok " & what
    End If
End Sub

Private Function V(x As Variant) As String
    If IsNull(x) Then V = "Null" Else V = CStr(x)
End Function

' the .ldb: its size and the records (computer, user) of 64 bytes
Private Sub Ldb(ByVal tag As String)
    Dim f As Integer, b() As Byte, n As Long, i As Long, s As String, pc As String, us As String, k As Long
    Dim p As String
    p = Left$(gP, Len(gP) - 4) & ".ldb"
    If Dir(p) = "" Then Out "  ldb " & tag & ": none": Exit Sub
    f = FreeFile
    Open p For Binary Access Read Shared As #f
    n = LOF(f)
    s = "  ldb " & tag & ": " & n & " bytes"
    If n > 0 Then
        ReDim b(0 To n - 1)
        Get #f, 1, b
        For i = 0 To n \ 64 - 1
            pc = "": us = ""
            For k = 0 To 31
                If b(i * 64 + k) = 0 Then Exit For
                pc = pc & Chr$(b(i * 64 + k))
            Next
            For k = 32 To 63
                If b(i * 64 + k) = 0 Then Exit For
                us = us & Chr$(b(i * 64 + k))
            Next
            s = s & " [" & Trim$(pc) & "|" & Trim$(us) & "]"
        Next
    End If
    Close #f
    Out s
End Sub

' the first record of the .ldb byte by byte: a text, its NUL, then spaces (&H20) to 32 bytes; the names masked
Private Sub Hex64(ByVal tag As String)
    Dim f As Integer, b() As Byte, n As Long, i As Long, s As String, p As String, h As Long, t As String, pad As String
    p = Left$(gP, Len(gP) - 4) & ".ldb"
    If Dir(p) = "" Then Out "  ldb bytes " & tag & ": none": Exit Sub
    f = FreeFile
    Open p For Binary Access Read Shared As #f
    n = LOF(f)
    If n >= 64 Then
        ReDim b(0 To 63)
        Get #f, 1, b
        For h = 0 To 1
            t = "": pad = ""
            For i = h * 32 To h * 32 + 31
                If b(i) = 0 Then Exit For
                t = t & Chr$(b(i))
            Next
            If i <= h * 32 + 31 Then
                pad = " NUL"
                For i = i + 1 To h * 32 + 31
                    If b(i) <> 32 Then pad = pad & " " & Hex$(b(i)): Exit For
                Next
                If i > h * 32 + 31 Then pad = pad & " spaces"
            End If
            s = s & "[" & M(t) & pad & "]"
        Next
    End If
    Close #f
    Out "  ldb bytes " & tag & ": " & s
End Sub

Private Sub PutFile(ByVal name As String, ByVal text As String)
    Dim f As Integer
    f = FreeFile
    Open gDir & "\" & name & ".tmp" For Output As #f
    Print #f, text
    Close #f
    ' (again while the other program reads the file: Windows deletes or replaces no file another has open)
    Dim k As Integer
    On Error Resume Next
    For k = 1 To 500
        Err.Clear
        If Dir(gDir & "\" & name) <> "" Then Kill gDir & "\" & name
        Err.Clear
        Name gDir & "\" & name & ".tmp" As gDir & "\" & name
        If Err.Number = 0 Then Exit For
        Sleep 20
    Next
End Sub

Private Function GetFile(ByVal name As String) As String
    Dim f As Integer, s As String
    On Error GoTo no
    If Dir(gDir & "\" & name) = "" Then Exit Function
    f = FreeFile
    Open gDir & "\" & name For Input As #f
    Line Input #f, s
    Close #f
    GetFile = s
    Exit Function
no:
    GetFile = ""
End Function

' A: B does its part of step n, its lines come into the output
Private Sub Turn(ByVal n As Integer)
    Dim t As Single, f As Integer, s As String
    PutFile "cmd.txt", CStr(n)
    t = Timer
    Do While GetFile("ack.txt") <> CStr(n)
        Sleep 50
        If Timer - t > 90 Then Out "  (B did not answer step " & n & ")": Exit Sub
    Loop
    If Dir(gDir & "\b" & n & ".txt") <> "" Then
        f = FreeFile
        Open gDir & "\b" & n & ".txt" For Input As #f
        Do Until EOF(f)
            Line Input #f, s
            Print #gF, s
        Loop
        Close #f
    End If
End Sub

Private Sub MakeDb(ByVal p As String)
    Dim db As DAO.Database, i As Long
    On Error Resume Next
    Kill p
    On Error GoTo 0
    Set db = DBEngine.CreateDatabase(p, dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(200), N LONG)"
    For i = 1 To 90
        db.Execute "INSERT INTO T VALUES (" & i & ", '" & String$(150, Chr$(96 + (i Mod 26) + 1)) & "', " & i & ")"
    Next
    db.Close
End Sub

Sub Main()
    Dim buf As String, n As Long
    buf = String$(64, 0): n = 64
    If GetComputerName(buf, n) Then gPc = Left$(buf, n)
    gDir = App.Path & "\sync"
    gP = App.Path & "\n4.mdb"
    If Trim$(Command$) = "B" Then RunB Else RunA
End Sub

' after a change: Jet writes it (its lazy commit) and frees the locks; before a read: the other's changes
Private Sub Settle()
    DBEngine.Idle dbRefreshCache
    Sleep 400
    DBEngine.Idle dbRefreshCache
End Sub

Private Function ReadN(ByVal db As DAO.Database, ByVal id As Long) As String
    Dim rs As DAO.Recordset
    On Error Resume Next
    DBEngine.Idle dbRefreshCache
    Set rs = db.OpenRecordset("SELECT N FROM T WHERE ID = " & id, dbOpenSnapshot)
    If Err.Number Then ReadN = "! " & Err.Number & " " & Err.Description: Err.Clear: Exit Function
    If rs.EOF Then ReadN = "(no row)" Else ReadN = V(rs!N)
    rs.Close
End Function

' an Edit of a row of a dynaset, cancelled
Private Sub TryEdit(rs As DAO.Recordset, ByVal id As Long, ByVal what As String)
    On Error Resume Next
    rs.FindFirst "ID = " & id
    rs.Edit
    Chk what
    rs.CancelUpdate
    Err.Clear
End Sub

' ---------------------------------------------------------------- A
Private Sub RunA()
    Dim cn As ADODB.Connection, ra As ADODB.Recordset, ws2 As DAO.Workspace, db2 As DAO.Database, rs2 As DAO.Recordset
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(gDir, vbDirectory) = "" Then MkDir gDir
    On Error Resume Next
    Kill gDir & "\*.*"
    On Error GoTo 0
    gF = FreeFile
    Open App.Path & "\expected\d_lock27.txt" For Output As #gF
    MakeDb gP
    Out "== 0 the file made"
    Ldb "after CreateDatabase"
    Shell """" & App.Path & "\" & App.EXEName & """ B", vbMinimizedNoFocus
    On Error Resume Next

    Out "== 1 the .ldb"
    Set dbA = DBEngine.OpenDatabase(gP)
    Chk "A open"
    Hex64 "A open"
    Ldb "A open"

    Out "== 2 B exclusive, read-only while A has it shared"
    Turn 2

    Out "== 3 A exclusive while B has it shared"
    dbA.Close
    Turn 3
    Set dbA = DBEngine.OpenDatabase(gP, True)
    Chk "A open exclusive"
    Set dbA = DBEngine.OpenDatabase(gP)
    Chk "A open shared"
    Ldb "both open"
    Turn 4
    Out "== 4 B open while A has it exclusive"
    dbA.Close
    Set dbA = DBEngine.OpenDatabase(gP, True)
    Chk "A open exclusive (B closed)"
    Turn 5
    dbA.Close
    Set dbA = DBEngine.OpenDatabase(gP)
    Chk "A open shared again"
    Turn 6

    Out "== 7 dbDenyWrite of A"
    Set rsT = dbA.OpenRecordset("T", dbOpenTable, dbDenyWrite)
    Chk "A deny write"
    Turn 7
    rsT.Close
    Out "== 8 dbDenyRead of A"
    Set rsT = dbA.OpenRecordset("T", dbOpenTable, dbDenyRead)
    Chk "A deny read"
    Turn 8
    rsT.Close
    Out "== 9 A deny write while B has the table open"
    Turn 9
    Set rsT = dbA.OpenRecordset("T", dbOpenTable, dbDenyWrite)
    Chk "A deny write"
    rsT.Close
    Set rsT = dbA.OpenRecordset("T", dbOpenTable, dbDenyRead)
    Chk "A deny read"
    rsT.Close

    Out "== 10 a table-type Edit of A (pessimistic)"
    Set rsT = dbA.OpenRecordset("T", dbOpenTable)
    rsT.Index = "PK"
    rsT.Seek "=", 57
    rsT.Edit
    Chk "A table edit 57"
    Settle
    Turn 10
    rsT.CancelUpdate
    rsT.Close
    Settle

    Out "== 11 a dynaset Edit of A (pessimistic), another Workspace of A"
    Set rsA = dbA.OpenRecordset("SELECT * FROM T ORDER BY ID", dbOpenDynaset)
    rsA.FindFirst "ID = 20"
    rsA.Edit
    Chk "A edit 20"
    Settle
    Turn 11
    Set ws2 = DBEngine.CreateWorkspace("w2", "admin", "")
    Set db2 = ws2.OpenDatabase(gP)
    Chk "A open in workspace 2"
    Set rs2 = db2.OpenRecordset("SELECT * FROM T ORDER BY ID", dbOpenDynaset)
    TryEdit rs2, 20, "A2 edit 20"
    TryEdit rs2, 21, "A2 edit 21"
    rs2.LockEdits = False
    rs2.FindFirst "ID = 22"
    rs2.Edit
    rs2!N = 2222
    rs2.Update
    Chk "A2 optimistic update 22"
    rs2.CancelUpdate
    Err.Clear
    rs2.Close
    db2.Close
    ws2.Close
    rsA!N = 2020
    rsA.Update
    Chk "A update 20"
    Settle
    Turn 12

    Out "== 13 a transaction of A, rolled back"
    DBEngine.Workspaces(0).BeginTrans
    dbA.Execute "UPDATE T SET N = 999 WHERE ID = 55", dbFailOnError
    Chk "A update 55 in a transaction"
    Out "  A reads 55: " & ReadN(dbA, 55)
    Settle
    Turn 13
    DBEngine.Workspaces(0).Rollback
    Chk "A rollback"
    Settle
    Out "  A reads 55 after the rollback: " & ReadN(dbA, 55)
    Turn 14

    Out "== 15 a transaction of A, committed"
    DBEngine.Workspaces(0).BeginTrans
    dbA.Execute "UPDATE T SET N = 3030 WHERE ID = 30", dbFailOnError
    Chk "A update 30 in a transaction"
    Settle
    Turn 15
    DBEngine.Workspaces(0).CommitTrans
    Chk "A commit"
    Settle
    Turn 16

    Out "== 17 an optimistic Edit of B, A changes the row"
    Turn 17
    dbA.Execute "UPDATE T SET N = 505 WHERE ID = 5", dbFailOnError
    Chk "A update 5"
    Settle
    Turn 18
    Settle
    Out "  A reads 5: " & ReadN(dbA, 5)

    Out "== 19 a row B deletes, in A's dynaset"
    rsA.Requery
    rsA.FindFirst "ID = 9"
    Out "  A at 9: " & V(rsA!N)
    Turn 19
    Settle
    Out "  A at 9 after B's delete: " & V(rsA!N)
    Chk "A read 9"
    rsA.Edit
    Chk "A edit 9"
    rsA.CancelUpdate
    Err.Clear
    rsA.MoveNext
    Out "  A next: " & V(rsA!ID)
    rsA.MovePrevious
    Out "  A previous: " & V(rsA!ID)
    Chk "A previous"
    rsA.MoveLast
    Out "  A count " & rsA.RecordCount
    rsA.Requery
    rsA.MoveLast
    Out "  A count after Requery " & rsA.RecordCount

    Out "== 20 AddNew of both"
    rsA.AddNew
    rsA!ID = 400
    rsA!N = 400
    rsA.Update
    Chk "A addnew 400"
    Settle
    Turn 20
    Settle
    ' Jet shows B's new row a moment later (its cache), so A asks again for a while.
    Dim w20 As Integer
    For w20 = 1 To 25
        rsA.Requery
        rsA.MoveLast
        If rsA.RecordCount >= 91 Then Exit For
        Settle
    Next
    Out "  A count after Requery " & rsA.RecordCount & ", last " & rsA!ID

    Out "== 21 DDL of B on a table A has open"
    Turn 21
    rsA.Close
    Settle
    Turn 22

    Out "== 23 ADO"
    Set cn = New ADODB.Connection
    cn.Mode = adModeShareExclusive
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & gP
    Chk "A ado exclusive while B has it"
    Set cn = New ADODB.Connection
    cn.Mode = adModeRead
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & gP
    Chk "A ado read"
    Out "  ado mode " & cn.Mode
    cn.Close
    Set cn = New ADODB.Connection
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & gP
    Chk "A ado open"
    Set ra = New ADODB.Recordset
    ra.Open "SELECT * FROM T WHERE ID = 75", cn, adOpenKeyset, adLockPessimistic
    Chk "A ado pessimistic"
    ra!N = 7575
    Chk "A ado change 75"
    Settle
    Turn 23
    ra.Update
    Chk "A ado update 75"
    ra.Close
    cn.Close
    Settle
    Ldb "A has it open"

    Out "== 24 the end"
    Turn 24
    Ldb "B closed"
    dbA.Close
    Ldb "A closed"
    PutFile "cmd.txt", "99"
    Out "done"
    Close #gF
End Sub

' ---------------------------------------------------------------- B
Private Sub RunB()
    Dim n As Integer, last As Integer
    Do
        n = Val(GetFile("cmd.txt"))
        If n = 99 Then Exit Do
        If n <> 0 And n <> last Then
            gF = FreeFile
            Open gDir & "\b" & n & ".txt" For Output As #gF
            StepB n
            Close #gF
            last = n
            PutFile "ack.txt", CStr(n)
        End If
        Sleep 30
    Loop
End Sub

Private Sub StepB(ByVal n As Integer)
    Dim db As DAO.Database, rs As DAO.Recordset
    On Error Resume Next
    Select Case n
    Case 2
        Set db = DBEngine.OpenDatabase(gP, True)
        Chk "B open exclusive"
        Set db = DBEngine.OpenDatabase(gP, False, True)
        Chk "B open read-only"
        Ldb "B read-only"
        db.Close
    Case 3
        Set dbB = DBEngine.OpenDatabase(gP)
        Chk "B open shared"
    Case 4
        dbB.Close
    Case 5
        Set dbB = DBEngine.OpenDatabase(gP)
        Chk "B open shared"
        Set dbB = DBEngine.OpenDatabase(gP, False, True)
        Chk "B open read-only"
    Case 6
        Set dbB = DBEngine.OpenDatabase(gP)
        Chk "B open shared"
    Case 7
        Set rs = dbB.OpenRecordset("SELECT * FROM T WHERE ID = 40", dbOpenDynaset)
        Chk "B open dynaset"
        Out "  B 40: " & V(rs!N)
        rs.Edit
        Chk "B edit 40"
        rs.CancelUpdate
        Err.Clear
        rs.AddNew
        rs!ID = 300
        rs.Update
        Chk "B addnew 300"
        rs.CancelUpdate
        Err.Clear
        rs.Close
        dbB.Execute "UPDATE T SET N = 4141 WHERE ID = 41", dbFailOnError
        Chk "B execute 41"
        Set rs = dbB.OpenRecordset("SELECT * FROM T WHERE ID = 42", dbOpenSnapshot)
        Chk "B open snapshot"
        Set rs = dbB.OpenRecordset("T", dbOpenTable)
        Chk "B open table"
        Set rs = dbB.OpenRecordset("T", dbOpenTable, dbDenyWrite)
        Chk "B open table deny write"
        Out "  B reads 41: " & ReadN(dbB, 41)
    Case 8
        Set rs = dbB.OpenRecordset("SELECT * FROM T WHERE ID = 42", dbOpenDynaset)
        Chk "B open dynaset"
        Set rs = dbB.OpenRecordset("SELECT * FROM T WHERE ID = 42", dbOpenSnapshot)
        Chk "B open snapshot"
        Set rs = dbB.OpenRecordset("T", dbOpenTable)
        Chk "B open table"
        dbB.Execute "UPDATE T SET N = 4242 WHERE ID = 42", dbFailOnError
        Chk "B execute 42"
    Case 9
        Set rsB = dbB.OpenRecordset("SELECT * FROM T ORDER BY ID", dbOpenDynaset)
        Chk "B dynaset"
    Case 10
        TryEdit rsB, 57, "B edit 57"
        TryEdit rsB, 58, "B edit 58 (the page of 57)"
        TryEdit rsB, 2, "B edit 2 (another page)"
        dbB.Execute "UPDATE T SET N = 5858 WHERE ID = 58"
        Chk "B execute 58"
        Out "  B rows affected " & dbB.RecordsAffected
        dbB.Execute "UPDATE T SET N = 5858 WHERE ID = 58", dbFailOnError
        Chk "B execute 58 dbFailOnError"
    Case 11
        TryEdit rsB, 20, "B edit 20"
        rsB.LockEdits = False
        rsB.FindFirst "ID = 21"
        rsB.Edit
        rsB!N = 2121
        rsB.Update
        Chk "B optimistic update 21 (the page of 20)"
        rsB.CancelUpdate
        Err.Clear
        rsB.LockEdits = True
    Case 12
        Out "  B reads 22: " & ReadN(dbB, 22)
        TryEdit rsB, 20, "B edit 20 after A's update"
    Case 13
        Out "  B reads 55: " & ReadN(dbB, 55)
        TryEdit rsB, 55, "B edit 55"
        TryEdit rsB, 56, "B edit 56 (the page of 55)"
        rsB.FindFirst "ID = 2"
        rsB.Edit
        rsB!N = 22
        rsB.Update
        Chk "B update 2 (another page)"
        dbB.Execute "UPDATE T SET N = 1111 WHERE ID = 11", dbFailOnError
        Chk "B execute 11 (another page)"
        dbB.Execute "UPDATE T SET N = 5656 WHERE ID = 56", dbFailOnError
        Chk "B execute 56 dbFailOnError"
        Settle
    Case 14
        Out "  B reads 55 after the rollback: " & ReadN(dbB, 55)
        TryEdit rsB, 55, "B edit 55 after the rollback"
        Out "  B reads 2: " & ReadN(dbB, 2)
    Case 15
        Out "  B reads 30 before the commit: " & ReadN(dbB, 30)
        TryEdit rsB, 30, "B edit 30"
    Case 16
        Out "  B reads 30 after the commit: " & ReadN(dbB, 30)
        TryEdit rsB, 30, "B edit 30 after the commit"
    Case 17
        rsB.LockEdits = False
        rsB.FindFirst "ID = 5"
        rsB.Edit
        Chk "B optimistic edit 5"
    Case 18
        rsB!N = 55
        rsB.Update
        Chk "B optimistic update 5"
        rsB.CancelUpdate
        Err.Clear
        rsB.LockEdits = True
        Settle
    Case 19
        dbB.Execute "DELETE FROM T WHERE ID = 9", dbFailOnError
        Chk "B delete 9"
        Settle
    Case 20
        rsB.AddNew
        rsB!ID = 401
        rsB!N = 401
        rsB.Update
        Chk "B addnew 401"
        Settle
    Case 21
        dbB.Execute "ALTER TABLE T ADD COLUMN X LONG", dbFailOnError
        Chk "B alter table T"
        dbB.Execute "CREATE INDEX IXN ON T (N)", dbFailOnError
        Chk "B create index on T"
        dbB.Execute "CREATE TABLE U (ID LONG)", dbFailOnError
        Chk "B create table U"
        dbB.Execute "DROP TABLE U", dbFailOnError
        Chk "B drop table U"
    Case 22
        rsB.Close
        Settle
        dbB.Execute "CREATE INDEX IXN ON T (N)", dbFailOnError
        Chk "B create index on T (no recordset open)"
    Case 23
        Set rs = dbB.OpenRecordset("SELECT * FROM T WHERE ID = 75", dbOpenDynaset)
        rs.Edit
        Chk "B edit 75"
        rs.CancelUpdate
        Err.Clear
        rs.Close
    Case 24
        dbB.Close
    End Select
End Sub
