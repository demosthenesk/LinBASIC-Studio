Attribute VB_Name = "ModStress"
Option Explicit
' Phase 27: four programs (this one, started by A as W1 .. W4) change the same rows of one .mdb at the same time:
' pessimistic Edit / Update of a counter, transfers between two rows in transactions (some rolled back), each change
' tried again while another holds the page. After them: no change lost, the transfers keep the sum, the file is
' whole (CompactDatabase reads and writes every page of it).

Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)

Private Const NROWS As Long = 200, NW As Long = 4, NIT As Long = 100
Private gF As Integer, gP As String

Private Sub Out(ByVal s As String)
    Print #gF, s
End Sub

Private Sub MakeDb(ByVal p As String)
    Dim db As DAO.Database, i As Long
    On Error Resume Next
    Kill p
    On Error GoTo 0
    Set db = DBEngine.CreateDatabase(p, dbLangGeneral, dbVersion40)
    db.Execute "CREATE TABLE Acc (ID LONG CONSTRAINT PK PRIMARY KEY, Bal LONG, Cnt LONG, Pad TEXT(100))"
    For i = 1 To NROWS
        db.Execute "INSERT INTO Acc VALUES (" & i & ", 1000, 0, '" & String$(80, "x") & "')"
    Next
    db.Close
End Sub

Sub Main()
    gP = App.Path & "\s4.mdb"
    If Left$(Trim$(Command$), 1) = "W" Then Worker Val(Mid$(Trim$(Command$), 2)) Else Parent
End Sub

Private Sub Parent()
    Dim i As Long, t As Single, n As Long, tot As Long, s As String, f As Integer, db As DAO.Database, rs As DAO.Recordset
    Dim gave As Long
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    gF = FreeFile
    Open App.Path & "\expected\d_lock27s.txt" For Output As #gF
    MakeDb gP
    For i = 1 To NW
        On Error Resume Next
        Kill App.Path & "\w" & i & ".txt"
        On Error GoTo 0
    Next
    For i = 1 To NW
        Shell """" & App.Path & "\" & App.EXEName & """ W" & i, vbMinimizedNoFocus
    Next
    t = Timer
    Do
        n = 0
        For i = 1 To NW
            If Dir(App.Path & "\w" & i & ".txt") <> "" Then n = n + 1
        Next
        If n = NW Or Timer - t > 600 Then Exit Do
        Sleep 200
    Loop
    Out "workers done: " & n
    For i = 1 To NW
        f = FreeFile
        Open App.Path & "\w" & i & ".txt" For Input As #f
        Line Input #f, s
        Close #f
        tot = tot + Val(Left$(s, InStr(s, " ") - 1))
        gave = gave + Val(Mid$(s, InStr(s, " ") + 1))
    Next
    Out "counter changes: " & tot & " (of " & NW * NIT & "), given up: " & gave
    Sleep 500
    Out "ldb after all: " & IIf(Dir(Left$(gP, Len(gP) - 4) & ".ldb") = "", "none", "there")
    ' the file as the workers left it
    Set db = DBEngine.OpenDatabase(gP)
    Set rs = db.OpenRecordset("SELECT Count(*) AS C, Sum(Bal) AS B, Sum(Cnt) AS N FROM Acc", dbOpenSnapshot)
    Out "rows " & rs!C & ", sum of balances " & rs!B & ", counters " & rs!N
    rs.Close
    db.Close
    On Error Resume Next
    Kill App.Path & "\s4c.mdb"
    On Error GoTo 0
    DBEngine.CompactDatabase gP, App.Path & "\s4c.mdb"
    Set db = DBEngine.OpenDatabase(App.Path & "\s4c.mdb")
    Set rs = db.OpenRecordset("SELECT Count(*) AS C, Sum(Bal) AS B, Sum(Cnt) AS N FROM Acc", dbOpenSnapshot)
    Out "compacted: rows " & rs!C & ", sum of balances " & rs!B & ", counters " & rs!N
    rs.Close
    db.Close
    Out "done"
    Close #gF
End Sub

' an error of the locks: tried again after a moment
Private Function Busy(ByVal e As Long) As Boolean
    Busy = e = 3260 Or e = 3188 Or e = 3218 Or e = 3197 Or e = 3186 Or e = 3187 Or e = 3189 Or e = 3202 Or e = 3008 Or e = 3009 Or e = 3211 Or e = 3262 Or e = 3261 Or e = 3734
End Function

Private Sub Worker(ByVal w As Long)
    Dim db As DAO.Database, rs As DAO.Recordset, it As Long, i As Long, j As Long, tries As Long, ok As Long, gave As Long
    Dim e As Long, f As Integer, inTx As Boolean
    DBEngine.SetOption dbLockRetry, 3
    DBEngine.SetOption dbLockDelay, 20
    Rnd -1
    Randomize w
    Set db = DBEngine.OpenDatabase(gP)
    Set rs = db.OpenRecordset("SELECT * FROM Acc ORDER BY ID", dbOpenDynaset)
    For it = 1 To NIT
        i = Int(Rnd * NROWS) + 1
        j = Int(Rnd * NROWS) + 1
        ' a counter: pessimistic Edit / Update
        tries = 0
        Do
            On Error Resume Next
            Err.Clear
            rs.FindFirst "ID = " & i
            rs.Edit
            If Err.Number = 0 Then rs!Cnt = rs!Cnt + 1
            If Err.Number = 0 Then rs.Update
            e = Err.Number
            On Error GoTo 0
            If e = 0 Then ok = ok + 1: Exit Do
            On Error Resume Next
            rs.CancelUpdate
            On Error GoTo 0
            tries = tries + 1
            If Not Busy(e) Or tries > 400 Then gave = gave + 1: Exit Do
            Sleep 5 + Int(Rnd * 20)
        Loop
        ' a transfer in a transaction (every seventh rolled back)
        If i <> j Then
            tries = 0
            Do
                On Error Resume Next
                Err.Clear
                DBEngine.Workspaces(0).BeginTrans
                inTx = True
                db.Execute "UPDATE Acc SET Bal = Bal - 5 WHERE ID = " & i, dbFailOnError
                If Err.Number = 0 Then db.Execute "UPDATE Acc SET Bal = Bal + 5 WHERE ID = " & j, dbFailOnError
                e = Err.Number
                If e = 0 Then
                    If it Mod 7 = 0 Then DBEngine.Workspaces(0).Rollback Else DBEngine.Workspaces(0).CommitTrans
                    e = Err.Number
                End If
                If e <> 0 Then DBEngine.Workspaces(0).Rollback
                Err.Clear
                On Error GoTo 0
                If e = 0 Then Exit Do
                tries = tries + 1
                If Not Busy(e) Or tries > 400 Then gave = gave + 1: Exit Do
                Sleep 5 + Int(Rnd * 20)
            Loop
        End If
    Next
    rs.Close
    db.Close
    f = FreeFile
    Open App.Path & "\w" & w & ".tmp" For Output As #f
    Print #f, ok & " " & gave
    Close #f
    Name App.Path & "\w" & w & ".tmp" As App.Path & "\w" & w & ".txt"
End Sub
