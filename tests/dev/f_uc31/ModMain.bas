Attribute VB_Name = "ModMain"
Option Explicit
' Phase 31: the UserConnection designer in run mode (VB6 oracle DEV-31 f_uc31)

Private Function Rows(rs As rdoResultset) As String
    Dim s As String, i As Integer
    On Error Resume Next
    If rs Is Nothing Then Rows = "(Nothing)": Exit Function
    Do Until rs.EOF
        s = s & " ("
        For i = 0 To rs.rdoColumns.Count - 1
            If i Then s = s & "|"
            s = s & rs(i)
        Next
        s = s & ")"
        rs.MoveNext
    Loop
    Chk "rows"
    Rows = s
End Function

Private Sub ListQueries(uc As UserConnection1)
    Dim q As rdoQuery, p As rdoParameter
    On Error Resume Next
    L "queries=" & uc.rdoQueries.Count
    If Err.Number Then Chk "queries count": Exit Sub
    For Each q In uc.rdoQueries
        L " q " & q.Name & " sql=[" & q.SQL & "] type=" & q.Type & " maxrows=" & q.MaxRows & " rowset=" & q.RowsetSize & _
          " timeout=" & q.QueryTimeout & " prepared=" & q.Prepared & " bind=" & q.BindThreshold & " keyset=" & q.KeysetSize & _
          " cursor=" & q.CursorType & " lock=" & q.LockType & " params=" & q.rdoParameters.Count
        Chk "query " & q.Name
        For Each p In q.rdoParameters
            L "   p " & p.Name & " dir=" & p.Direction & " type=" & p.Type & " value=[" & p.Value & "]"
            Chk "param"
        Next
    Next
    Chk "queries"
End Sub

Sub Main()
    Dim uc As UserConnection1, uc2 As UserConnection1, cn As rdoConnection, rs As rdoResultset
    Dim db As String, n As Long, x As Variant
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    gPath = App.Path
    On Error Resume Next
    db = App.Path & "\uc31.db"
    If Dir(db) <> "" Then Kill db
    Set cn = rdoEngine.rdoEnvironments(0).OpenConnection("", rdDriverNoPrompt, False, "Driver={SQLite3 ODBC Driver};Database=" & db)
    Chk "open"
    cn.Execute "CREATE TABLE Authors (Au_ID INTEGER PRIMARY KEY, Author VARCHAR(50), YearBorn INTEGER)"
    cn.Execute "INSERT INTO Authors VALUES (1, 'Adams, Pat', 1950)"
    cn.Execute "INSERT INTO Authors VALUES (2, 'Brown, Lee', 1962)"
    cn.Execute "INSERT INTO Authors VALUES (3, 'Clark, Kim', 1971)"
    cn.Execute "INSERT INTO Authors VALUES (4, 'Davis, Sam', 1948)"
    cn.Execute "INSERT INTO Authors VALUES (5, 'Evans, Jo', 1980)"
    cn.Execute "CREATE TABLE Titles (Title VARCHAR(80), Au_ID INTEGER, Yr INTEGER)"
    cn.Execute "INSERT INTO Titles VALUES ('Basic One', 1, 1990)"
    cn.Execute "INSERT INTO Titles VALUES ('Basic Two', 1, 1995)"
    cn.Execute "INSERT INTO Titles VALUES ('Data Ways', 2, 2001)"
    cn.Execute "INSERT INTO Titles VALUES ('Old Code', 1, 1985)"
    Chk "fill"
    cn.Close
    Set cn = Nothing

    L "== new"
    Set uc = New UserConnection1
    Chk "new"
    L "typename=" & TypeName(uc) & " name=[" & uc.Name & "] cursor=" & uc.CursorDriver & " login=" & uc.LoginTimeout & _
      " qtime=" & uc.QueryTimeout & " async=" & uc.AsyncCheckInterval
    Chk "props"
    L "connect=[" & uc.Connect & "]"
    Chk "connect"
    L "hello=" & uc.Hello("you")
    Chk "hello"
    ListQueries uc
    uc.qCount
    Chk "query before the connection"
    L "lqr nothing=" & (uc.LastQueryResults Is Nothing)
    Chk "lqr"

    L "== establish"
    uc.Connect = "Driver={SQLite3 ODBC Driver};Database=" & db & "WRONG"
    Chk "set connect"
    L "connect=[" & Mask(uc.Connect) & "]"
    uc.EstablishConnection rdDriverNoPrompt, False
    Chk "establish"
    L "after: name=[" & Mask(uc.Name) & "] connect=[" & Cut(Mask(uc.Connect)) & "] updatable=" & uc.Updatable & _
      " executing=" & uc.StillExecuting & " trans=" & uc.Transactions
    Chk "after"
    ListQueries uc

    L "== queries"
    uc.qByYear 1949
    Chk "qByYear"
    Set rs = uc.LastQueryResults
    Chk "lqr"
    L "qByYear:" & Rows(rs) & " type=" & rs.Type
    Chk "rs type"
    L "param after=" & uc.rdoQueries("qByYear").rdoParameters(0).Value
    Chk "param after"
    uc.qTitles "1", 1990
    Chk "qTitles"
    L "qTitles:" & Rows(uc.LastQueryResults)
    uc.qCount
    Chk "qCount"
    L "qCount:" & Rows(uc.LastQueryResults)
    uc.qAdd "New Book", 3, 2005
    Chk "qAdd"
    L "qAdd rows=" & uc.RowsAffected & " lqr nothing=" & (uc.LastQueryResults Is Nothing)
    Chk "qAdd rows"
    uc.qByYear "x"
    Chk "qByYear x"

    L "== cancel"
    gCancel = True
    uc.qCount
    Chk "qCount cancelled"
    gCancel = False

    L "== connection methods"
    uc.Execute "UPDATE Authors SET YearBorn = YearBorn + 1 WHERE Au_ID < 3"
    Chk "execute"
    L "execute rows=" & uc.RowsAffected
    Set rs = uc.OpenResultset("SELECT Au_ID, YearBorn FROM Authors WHERE Au_ID < 3 ORDER BY Au_ID")
    Chk "openresultset"
    L "open:" & Rows(rs)
    rs.Close
    uc.BeginTrans
    uc.Execute "DELETE FROM Titles"
    uc.RollbackTrans
    Chk "trans"
    uc.qCount
    L "after rollback:" & Rows(uc.LastQueryResults)
    Set rs = uc.OpenResultset("SELECT COUNT(*) FROM Titles")
    L "titles:" & Rows(rs)
    rs.Close
    Set rs = Nothing
    L "resultsets=" & uc.rdoResultsets.Count
    Chk "resultsets"
    Dim q As rdoQuery
    Set q = uc.CreateQuery("qTmp", "SELECT YearBorn FROM Authors WHERE Au_ID = ?")
    Chk "createquery"
    q.rdoParameters(0).Value = 2
    Chk "qTmp param"
    Set rs = q.OpenResultset()
    L "qTmp:" & Rows(rs) & " queries=" & uc.rdoQueries.Count
    Chk "qTmp"
    rs.Close
    q.Close
    Set q = Nothing
    L "queries after close=" & uc.rdoQueries.Count
    Chk "queries after close"

    L "== close"
    uc.Close
    Chk "close"
    uc.qCount
    Chk "qCount after close"
    L "connect after close=[" & Cut(Mask(uc.Connect)) & "]"
    uc.EstablishConnection rdDriverNoPrompt
    Chk "establish again"
    uc.qCount
    Chk "qCount again"
    L "again:" & Rows(uc.LastQueryResults)
    uc.Close
    Chk "close 2"
    Set uc = Nothing
    L "set nothing done"

    L "== second designer"
    Dim u3 As UserConnection2
    Set u3 = New UserConnection2
    L "uc2 name=[" & u3.Name & "] connect=[" & u3.Connect & "] cursor=" & u3.CursorDriver & " login=" & u3.LoginTimeout & _
      " qtime=" & u3.QueryTimeout
    Chk "uc2"
    Set u3 = Nothing

    L "== bad"
    Set uc2 = New UserConnection1
    uc2.Connect = "Driver={No Such Driver};Database=x"
    uc2.EstablishConnection rdDriverNoPrompt
    Chk "bad establish"
    uc2.qCount
    Chk "bad query"
    Set uc2 = Nothing
    L "end"
    LogClose
End Sub
