Attribute VB_Name = "ModLink"
Option Explicit
' Phase 27: the locks through linked tables (a front-end .mdb whose table LT is linked to T of a back-end .mdb, the
' usual way of a program shared by several users). Two programs (this one, and B started by A), each with its own
' front-end, both linked to the same back-end; B also opens the back-end itself. Every change is settled.
' The name of the computer is written as <pc>, the folder of the program as <dir>.

Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Private Declare Function GetComputerName Lib "kernel32" Alias "GetComputerNameA" (ByVal buf As String, n As Long) As Long

Private gPc As String, gDir As String, gF As Integer, gBack As String
Private dbA As DAO.Database, rsA As DAO.Recordset
Private dbB As DAO.Database, rsB As DAO.Recordset, dbBB As DAO.Database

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

' the .ldb of a file: its records (computer, user)
Private Sub Ldb(ByVal p As String, ByVal tag As String)
    Dim f As Integer, b() As Byte, n As Long, i As Long, s As String, pc As String, us As String, k As Long
    p = Left$(p, Len(p) - 4) & ".ldb"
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

Private Sub PutFile(ByVal nm As String, ByVal text As String)
    Dim f As Integer
    f = FreeFile
    Open gDir & "\" & nm & ".tmp" For Output As #f
    Print #f, text
    Close #f
    ' (again while the other program reads the file: Windows deletes or replaces no file another has open)
    Dim k As Integer
    On Error Resume Next
    For k = 1 To 500
        Err.Clear
        If Dir(gDir & "\" & nm) <> "" Then Kill gDir & "\" & nm
        Err.Clear
        Name gDir & "\" & nm & ".tmp" As gDir & "\" & nm
        If Err.Number = 0 Then Exit For
        Sleep 20
    Next
End Sub

Private Function GetFile(ByVal nm As String) As String
    Dim f As Integer, s As String
    On Error GoTo no
    If Dir(gDir & "\" & nm) = "" Then Exit Function
    f = FreeFile
    Open gDir & "\" & nm For Input As #f
    Line Input #f, s
    Close #f
    GetFile = s
    Exit Function
no:
    GetFile = ""
End Function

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

Private Sub Settle()
    DBEngine.Idle dbRefreshCache
    Sleep 400
    DBEngine.Idle dbRefreshCache
End Sub

Private Function ReadN(ByVal db As DAO.Database, ByVal tbl As String, ByVal id As Long) As String
    Dim rs As DAO.Recordset
    On Error Resume Next
    DBEngine.Idle dbRefreshCache
    Set rs = db.OpenRecordset("SELECT N FROM " & tbl & " WHERE ID = " & id, dbOpenSnapshot)
    If Err.Number Then ReadN = "! " & Err.Number & " " & Err.Description: Err.Clear: Exit Function
    If rs.EOF Then ReadN = "(no row)" Else ReadN = V(rs!N)
    rs.Close
End Function

Private Sub TryEdit(rs As DAO.Recordset, ByVal id As Long, ByVal what As String)
    On Error Resume Next
    rs.FindFirst "ID = " & id
    rs.Edit
    Chk what
    rs.CancelUpdate
    Err.Clear
End Sub

' a front-end with the link LT to T of the back-end
Private Sub MakeFront(ByVal p As String)
    Dim db As DAO.Database, td As DAO.TableDef
    On Error Resume Next
    Kill p
    On Error GoTo 0
    Set db = DBEngine.CreateDatabase(p, dbLangGeneral, dbVersion40)
    Set td = db.CreateTableDef("LT")
    td.Connect = ";DATABASE=" & gBack
    td.SourceTableName = "T"
    db.TableDefs.Append td
    db.Close
End Sub

Sub Main()
    Dim buf As String, n As Long
    buf = String$(64, 0): n = 64
    If GetComputerName(buf, n) Then gPc = Left$(buf, n)
    gDir = App.Path & "\sync"
    gBack = App.Path & "\back.mdb"
    If Trim$(Command$) = "B" Then RunB Else RunA
End Sub

Private Sub RunA()
    Dim db As DAO.Database, i As Long
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(gDir, vbDirectory) = "" Then MkDir gDir
    On Error Resume Next
    Kill gDir & "\*.*"
    Kill gBack
    On Error GoTo 0
    gF = FreeFile
    Open App.Path & "\expected\d_lock27l.txt" For Output As #gF
    Set db = DBEngine.CreateDatabase(gBack, dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE T (ID LONG CONSTRAINT PK PRIMARY KEY, Name TEXT(200), N LONG)"
    For i = 1 To 90
        db.Execute "INSERT INTO T VALUES (" & i & ", '" & String$(150, Chr$(96 + (i Mod 26) + 1)) & "', " & i & ")"
    Next
    db.Close
    MakeFront App.Path & "\frontA.mdb"
    MakeFront App.Path & "\frontB.mdb"
    Shell """" & App.Path & "\" & App.EXEName & """ B", vbMinimizedNoFocus
    On Error Resume Next

    Out "== 1 the fronts open"
    Set dbA = DBEngine.OpenDatabase(App.Path & "\frontA.mdb")
    Chk "A open front"
    Ldb gBack, "back after A's open"
    Set rsA = dbA.OpenRecordset("SELECT * FROM LT ORDER BY ID", dbOpenDynaset)
    Chk "A dynaset of LT"
    Ldb gBack, "back after A's dynaset"
    Turn 1
    Ldb gBack, "back, both"

    Out "== 2 an Edit of A through the link"
    rsA.FindFirst "ID = 20"
    rsA.Edit
    Chk "A edit 20"
    Settle
    Turn 2
    rsA!N = 2020
    rsA.Update
    Chk "A update 20"
    Settle
    Turn 3

    Out "== 4 a transaction of A through the link"
    DBEngine.Workspaces(0).BeginTrans
    dbA.Execute "UPDATE LT SET N = 999 WHERE ID = 55", dbFailOnError
    Chk "A update 55 in a transaction"
    Settle
    Turn 4
    DBEngine.Workspaces(0).Rollback
    Chk "A rollback"
    Settle
    Turn 5

    Out "== 6 the back-end exclusive"
    Turn 6
    Set db = DBEngine.OpenDatabase(gBack, True)
    Chk "A open back exclusive"

    Out "== 7 the end"
    rsA.Close
    dbA.Close
    Turn 7
    Ldb gBack, "back, all closed"
    PutFile "cmd.txt", "99"
    Out "done"
    Close #gF
End Sub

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
    Case 1
        Set dbB = DBEngine.OpenDatabase(App.Path & "\frontB.mdb")
        Chk "B open front"
        Set rsB = dbB.OpenRecordset("SELECT * FROM LT ORDER BY ID", dbOpenDynaset)
        Chk "B dynaset of LT"
        Set dbBB = DBEngine.OpenDatabase(gBack)
        Chk "B open back"
    Case 2
        TryEdit rsB, 20, "B edit 20 through the link"
        TryEdit rsB, 21, "B edit 21 (the page of 20)"
        TryEdit rsB, 2, "B edit 2 (another page)"
        Set rs = dbBB.OpenRecordset("SELECT * FROM T ORDER BY ID", dbOpenDynaset)
        TryEdit rs, 20, "B edit 20 in the back-end"
        rs.Close
        dbB.Execute "UPDATE LT SET N = 2121 WHERE ID = 21", dbFailOnError
        Chk "B execute 21 through the link"
    Case 3
        TryEdit rsB, 20, "B edit 20 after A's update"
    Case 4
        Out "  B reads 55 through the link: " & ReadN(dbB, "LT", 55)
        TryEdit rsB, 55, "B edit 55"
        TryEdit rsB, 2, "B edit 2 (another page)"
        dbBB.Execute "UPDATE T SET N = 5656 WHERE ID = 56", dbFailOnError
        Chk "B execute 56 in the back-end"
    Case 5
        Out "  B reads 55 after the rollback: " & ReadN(dbB, "LT", 55)
        TryEdit rsB, 55, "B edit 55 after the rollback"
    Case 6
        Set db = DBEngine.OpenDatabase(gBack, True)
        Chk "B open back exclusive"
    Case 7
        rsB.Close
        dbB.Close
        dbBB.Close
    End Select
End Sub
