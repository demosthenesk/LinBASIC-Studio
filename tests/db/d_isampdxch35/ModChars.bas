Attribute VB_Name = "ModChars"
Option Explicit
' Phase 28 oracle i11: the characters of the OEM code page Jet gives (Paradox, dBASE: ch\CHARS.DB / CHARS.DBF made by
' i11.py with the bytes 128-255), the indexes of a keyed table of Jet 3.5.
Private gF As Integer, gV As String

Private Sub Out(ByVal s As String)
    Print #gF, Replace(s, App.Path, "<dir>")
End Sub

Private Sub Codes(ByVal kind As String)
    Dim db As DAO.Database, rs As DAO.Recordset, s As String, i As Integer, t As String
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(App.Path & "\ch", False, True, kind & ";")
    If Err.Number Then Out "  ! open " & kind & ": " & Err.Number & " " & Err.Description: Err.Clear: Exit Sub
    Set rs = db.OpenRecordset("SELECT * FROM CHARS", dbOpenSnapshot)
    If Err.Number Then Out "  ! " & kind & ": " & Err.Number & " " & Err.Description: Err.Clear: Exit Sub
    Out "== " & kind
    Do While Not rs.EOF
        t = rs.Fields(0).Value & ""
        s = ""
        For i = 1 To Len(t)
            s = s & " " & Hex$(AscW(Mid$(t, i, 1)))
        Next
        Out "  " & Len(t) & ":" & s
        rs.MoveNext
    Loop
    rs.Close
    db.Close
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

Private Sub Idx(ByVal db As DAO.Database, ByVal tn As String)
    Dim t As DAO.TableDef, ix As DAO.Index, s As String
    On Error Resume Next
    db.TableDefs.Refresh
    Set t = db.TableDefs(tn)
    For Each ix In t.Indexes
        s = s & " " & ix.Name & "(" & ix.Fields & IIf(ix.Primary, " P", "") & IIf(ix.Unique, " U", "") & ")"
    Next
    Out "  indexes of " & tn & ":" & s
    Err.Clear
End Sub

Private Sub Files(ByVal d As String)
    Dim f As String, s As String, nm() As String, n As Integer, i As Integer, j As Integer, x As String
    ReDim nm(0)
    f = Dir$(d & "\*.*")
    Do While Len(f)
        ReDim Preserve nm(n): nm(n) = UCase$(f): n = n + 1
        f = Dir$()
    Loop
    ' (LinBASIC test: sorted - Dir$ gives the order of the folder of the VM's share)
    For i = 0 To n - 2
        For j = i + 1 To n - 1
            If nm(j) < nm(i) Then x = nm(i): nm(i) = nm(j): nm(j) = x
        Next
    Next
    For i = 0 To n - 1: s = s & " " & nm(i): Next
    Out "  files:" & s
End Sub

Sub Main()
    Dim db As DAO.Database, d As String, rs As DAO.Recordset
    gV = IIf(Left$(DBEngine.Version, 3) = "3.6", "36", "35")
    gF = FreeFile
    Open App.Path & "\expected\d_isampdxch35.txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    Codes "Paradox 4.x"
    Codes "dBASE III"
    Codes "dBASE IV"
    If gV = "35" Then
        d = App.Path & "\out35"
        On Error Resume Next
        MkDir d
        Kill d & "\*.*"
        On Error GoTo 0
        Set db = DBEngine.OpenDatabase(d, False, False, "Paradox 5.x;")
        Exe db, "CREATE TABLE K (ID LONG, Name TEXT(20), Amount DOUBLE, CONSTRAINT PrimaryKey PRIMARY KEY (ID))"
        Exe db, "CREATE INDEX IxName ON K (Name)"
        Exe db, "CREATE UNIQUE INDEX IxAmt ON K (Amount)"
        Exe db, "CREATE INDEX IxTwo ON K (Name, Amount)"
        Exe db, "CREATE INDEX IxDesc ON K (Name DESC)"
        Idx db, "K"
        Files d
        Exe db, "INSERT INTO K VALUES (2, 'b', 1.5)"
        Exe db, "INSERT INTO K VALUES (1, 'a', 2.5)"
        Exe db, "INSERT INTO K VALUES (3, 'a', 1.5)"
        Exe db, "CREATE INDEX IxLate ON K (Amount)"
        Exe db, "DROP INDEX IxName ON K"
        Idx db, "K"
        Files d
        On Error Resume Next
        Set rs = db.OpenRecordset("K", dbOpenTable)
        rs.Index = "IxTwo"
        Out "  IxTwo: " & Err.Number
        Do While Not rs.EOF
            Out "    " & rs!ID & " " & rs!Name & " " & rs!Amount
            rs.MoveNext
        Loop
        rs.Close
        db.Close
    End If
    Out "== end"
    Close #gF
End Sub
