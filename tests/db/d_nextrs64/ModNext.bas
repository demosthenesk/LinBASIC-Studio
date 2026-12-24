Attribute VB_Name = "ModNext"
Option Explicit

' d_nextrs64: Recordset.NextRecordset against a real SQL Server (Phase 64 part 2) - the result sets of a batch and of
' stored procedures, the results of statements without rows (closed recordsets, RecordsAffected), Nothing at the end,
' server and client cursors, PRINT / RAISERROR messages in Errors and InfoMessage, output parameters and the return
' value after the last result, errors in the middle of a batch, and the cases ADO refuses. Both providers of SQL
' Server: SQLOLEDB and MSDASQL with the "SQL Server" ODBC driver. The server comes from server.txt next to the
' program (Data Source, SQL user, password); without it the test only writes SKIP. It makes its procedures in tempdb
' (lbnr64_*) and drops them at the end.

Private gDS As String, gU As String, gPW As String
Public gEv As CEv

' a message without the prefixes of the ODBC driver ([Microsoft][ODBC SQL Server Driver][SQL Server] ...)
Public Function Strip(ByVal s As String) As String
    Dim j As Long
    Do While Left$(s, 1) = "["
        j = InStr(s, "]")
        If j = 0 Then Exit Do
        s = Mid$(s, j + 1)
    Loop
    Strip = s
End Function

Private Function B(ByVal x As Boolean) As String
    If x Then B = "T" Else B = "F"
End Function

Private Sub ChkE(ByVal what As String)
    If Err.Number <> 0 Then
        Out "  ! " & what & ": " & Err.Number & " " & Strip(Err.Description) & " [" & Err.Source & "]"
        Err.Clear
    End If
End Sub

Private Sub ShowErrs(cn As ADODB.Connection, ByVal what As String)
    Dim e As ADODB.Error
    On Error Resume Next
    Out "  errors " & what & ": " & cn.Errors.Count
    For Each e In cn.Errors
        Out "    e " & e.Number & " native " & e.NativeError & " state " & e.SQLState & " " & Strip(e.Description) & " [" & e.Source & "]"
    Next
End Sub

Private Function StateOf(rs As ADODB.Recordset) As String
    If rs Is Nothing Then StateOf = "Nothing" Else StateOf = CStr(rs.State)
End Function

' a recordset: its state, cursor, fields and rows (read to the end)
Private Sub ShowRs(rs As ADODB.Recordset, ByVal title As String)
    Dim s As String, i As Integer, n As Long
    On Error Resume Next
    If rs Is Nothing Then
        Out "  " & title & ": Nothing"
        Exit Sub
    End If
    Out "  " & title & ": State " & rs.State & " CursorType " & rs.CursorType & " LockType " & rs.LockType & " CursorLocation " & rs.CursorLocation
    ChkE title & " props"
    If rs.State = 0 Then Exit Sub
    Out "    RecordCount " & rs.RecordCount & " BOF " & B(rs.BOF) & " EOF " & B(rs.EOF)
    s = "    fields"
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & ":" & rs.Fields(i).Type
    Next
    Out s
    Do Until rs.EOF
        s = "   "
        For i = 0 To rs.Fields.Count - 1
            s = s & " " & V(rs.Fields(i).Value)
        Next
        Out s
        n = n + 1
        rs.MoveNext
        If n > 20 Or Err.Number <> 0 Then Exit Do
    Loop
    ChkE title & " rows"
    Out "    rows " & n
End Sub

' the following results of rs, until Nothing (errors and parameters after each, when given)
Private Sub Walk(cn As ADODB.Connection, rs As ADODB.Recordset, ByVal errs As Boolean, Optional cmd As ADODB.Command)
    Dim k As Integer, ra As Long, nx As ADODB.Recordset, cur As ADODB.Recordset
    On Error Resume Next
    Set cur = rs
    For k = 2 To 9
        ra = -99
        Set nx = cur.NextRecordset(ra)
        ChkE "next " & k
        Out "  next " & k & ": ra " & ra & " old " & StateOf(cur) & " same " & B(nx Is cur)
        If errs Then ShowErrs cn, "next " & k
        If Not cmd Is Nothing Then ShowPars cmd, "next " & k
        ShowRs nx, "rs" & k
        If nx Is Nothing Then Exit For
        Set cur = nx
    Next
End Sub

Private Sub ShowPars(cmd As ADODB.Command, ByVal what As String)
    Dim p As ADODB.Parameter, s As String
    On Error Resume Next
    s = "  params " & what & ":"
    For Each p In cmd.Parameters
        s = s & " " & p.Name & "=" & V(p.Value)
    Next
    Out s
    ChkE "params"
End Sub

Private Sub Batch(cn As ADODB.Connection, ByVal title As String, ByVal sql As String, ByVal errs As Boolean)
    Dim rs As ADODB.Recordset, ra As Long
    On Error Resume Next
    Out "-- " & title
    ra = -99
    Set rs = cn.Execute(sql, ra)
    ChkE "execute"
    Out "  execute: ra " & ra
    If errs Then ShowErrs cn, "execute"
    ShowRs rs, "rs1"
    If Not rs Is Nothing Then Walk cn, rs, errs
End Sub

Private Sub OpenBatch(cn As ADODB.Connection, ByVal title As String, ByVal sql As String, ByVal loc As Integer, ByVal ct As Integer, ByVal lt As Integer)
    Dim rs As ADODB.Recordset
    On Error Resume Next
    Out "-- " & title
    Set rs = New ADODB.Recordset
    rs.CursorLocation = loc
    rs.Open sql, cn, ct, lt
    ChkE "open"
    ShowErrs cn, "open"
    ShowRs rs, "rs1"
    Walk cn, rs, True
End Sub

Private Sub Scen(ByVal label As String, ByVal cs As String)
    Dim cn As ADODB.Connection, rs As ADODB.Recordset, nx As ADODB.Recordset, cmd As ADODB.Command, ra As Long
    On Error Resume Next
    Out "==== " & label
    Set cn = New ADODB.Connection
    cn.Open cs
    If Err.Number Then ChkE "open " & label: Exit Sub
    Set gEv = New CEv
    Set gEv.cn = cn

    Batch cn, label & " A: three selects", "select 1 as a select 'x' as b, 2 as c select 3 as d where 1 = 0", False
    Batch cn, label & " B: statements without rows (nocount off)", "set nocount off create table #c (i int) insert #c values (1) insert #c values (2) update #c set i = i + 1 select i from #c delete #c drop table #c", False
    Batch cn, label & " C: the same with nocount on", "set nocount on create table #c (i int) insert #c values (1) insert #c values (2) update #c set i = i + 1 select i from #c delete #c drop table #c set nocount off", False
    Batch cn, label & " D: only statements without rows", "set nocount off create table #c (i int) insert #c values (1) insert #c values (2) drop table #c", False
    OpenBatch cn, label & " E: Open, server forward-only", "select 1 as a select 2 as b", adUseServer, adOpenForwardOnly, adLockReadOnly
    OpenBatch cn, label & " F: Open, server keyset optimistic", "select 1 as a select 2 as b", adUseServer, adOpenKeyset, adLockOptimistic
    OpenBatch cn, label & " G: Open, client static batch optimistic", "select 1 as a select 2 as b", adUseClient, adOpenStatic, adLockBatchOptimistic
    ' (SQLOLEDB's row counts of the statements in a procedure: d_nextrsw64 - FreeTDS on Linux does not give them)
    If label = "MSDASQL" Then Batch cn, label & " H: procedure with row counts", "exec lbnr64_q", False
    Batch cn, label & " I: PRINT between the results", "print 'm1' select 1 as a print 'm2' select 2 as b print 'm3'", True
    Batch cn, label & " I2: two PRINTs, then a select", "print 'a1' print 'a2' select 1 as a", True
    Batch cn, label & " I3: procedure, two PRINTs, then a select", "exec lbnr64_r", True
    Batch cn, label & " J: an error in the middle", "select 1 as a raiserror('boom', 16, 1) select 2 as b", True
    Batch cn, label & " K: an error first", "raiserror('first', 16, 1) select 3 as c", True

    Out "-- " & label & " L: procedure, output parameter and return value (Command)"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "lbnr64_p"
    cmd.CommandType = adCmdStoredProc
    cmd.Parameters.Append cmd.CreateParameter("RETURN_VALUE", adInteger, adParamReturnValue)
    cmd.Parameters.Append cmd.CreateParameter("@a", adInteger, adParamInput, , 5)
    cmd.Parameters.Append cmd.CreateParameter("@b", adInteger, adParamOutput)
    ChkE "params"
    ra = -99
    Set rs = cmd.Execute(ra)
    ChkE "execute"
    Out "  execute: ra " & ra
    ShowErrs cn, "execute"
    ShowPars cmd, "execute"
    ShowRs rs, "rs1"
    If Not rs Is Nothing Then Walk cn, rs, True, cmd
    rs.Close
    ChkE "close"
    Set rs = Nothing
    ShowPars cmd, "after close"

    Out "-- " & label & " L1: the same, the first recordset closed at once"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "lbnr64_p"
    cmd.CommandType = adCmdStoredProc
    cmd.Parameters.Append cmd.CreateParameter("RETURN_VALUE", adInteger, adParamReturnValue)
    cmd.Parameters.Append cmd.CreateParameter("@a", adInteger, adParamInput, , 6)
    cmd.Parameters.Append cmd.CreateParameter("@b", adInteger, adParamOutput)
    Set rs = cmd.Execute
    ChkE "execute"
    rs.Close
    ChkE "close"
    Set rs = Nothing
    ShowPars cmd, "after close"
    ShowErrs cn, "after close"

    Out "-- " & label & " L4: procedure without rows, output parameter and return value"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "lbnr64_o"
    cmd.CommandType = adCmdStoredProc
    cmd.Parameters.Append cmd.CreateParameter("RETURN_VALUE", adInteger, adParamReturnValue)
    cmd.Parameters.Append cmd.CreateParameter("@a", adInteger, adParamInput, , 41)
    cmd.Parameters.Append cmd.CreateParameter("@b", adInteger, adParamOutput)
    ra = -99
    Set rs = cmd.Execute(ra)
    ChkE "execute"
    Out "  execute: ra " & ra & " state " & StateOf(rs)
    ShowPars cmd, "execute"
    ShowErrs cn, "execute"
    Set nx = rs.NextRecordset(ra)
    ChkE "next"
    Out "  next: ra " & ra & " new " & StateOf(nx)
    ShowPars cmd, "next"
    cmd.Parameters("@a").Value = 1
    cmd.Execute ra, , adExecuteNoRecords
    ChkE "execute no records"
    Out "  no records: ra " & ra
    ShowPars cmd, "no records"

    Out "-- " & label & " L2: Command without parameters, PRINT"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "print 'c1' select 1 as a"
    Set rs = cmd.Execute
    ChkE "execute"
    ShowErrs cn, "execute"
    ShowRs rs, "rs1"
    If Not rs Is Nothing Then Walk cn, rs, True

    ' (SQLOLEDB's L3: d_nextrsw64)
    If label = "MSDASQL" Then
        Out "-- " & label & " L3: Command with a parameter, PRINT"
        Set cmd = New ADODB.Command
        Set cmd.ActiveConnection = cn
        cmd.CommandText = "print 'c2' select ? as a"
        cmd.Parameters.Append cmd.CreateParameter("p1", adInteger, adParamInput, , 7)
        Set rs = cmd.Execute
        ChkE "execute"
        ShowErrs cn, "execute"
        ShowRs rs, "rs1"
        If Not rs Is Nothing Then Walk cn, rs, True
    End If

    Out "-- " & label & " M: Command, one parameter for each statement"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "select ? as a select ? as b"
    cmd.Parameters.Append cmd.CreateParameter("p1", adInteger, adParamInput, , 11)
    cmd.Parameters.Append cmd.CreateParameter("p2", adInteger, adParamInput, , 22)
    Set rs = cmd.Execute
    ChkE "execute"
    ShowRs rs, "rs1"
    If Not rs Is Nothing Then Walk cn, rs, False

    Out "-- " & label & " N: a single select"
    Set rs = cn.Execute("select 4 as e")
    ChkE "execute"
    Set nx = rs.NextRecordset(ra)
    ChkE "next"
    Out "  next: ra " & ra & " old " & StateOf(rs) & " new " & StateOf(nx)

    Out "-- " & label & " O: the first rows not read"
    Set rs = cn.Execute("select 1 as a union all select 2 union all select 3 select 'z' as b")
    ChkE "execute"
    Out "  first a " & V(rs.Fields(0).Value)
    Set nx = rs.NextRecordset
    ChkE "next"
    ShowRs nx, "rs2"

    Set cmd = Nothing                           ' (no Command bound to the connection: see P6)
    Out "-- " & label & " P: another statement while results are pending"
    Set rs = cn.Execute("select 1 as a select 2 as b")
    ChkE "execute"
    Set nx = cn.Execute("select 9 as z")
    ChkE "other execute"
    ShowRs nx, "other"
    Set nx = rs.NextRecordset
    ChkE "next"
    ShowRs nx, "rs2"

    Out "-- " & label & " P2: another statement while the rows of a single select are pending"
    Set rs = cn.Execute("select 1 as a union all select 2")
    ChkE "execute"
    Set nx = Nothing
    Set nx = cn.Execute("select 9 as z")
    ChkE "other execute"
    ShowRs nx, "other"
    ShowRs rs, "rs1"

    Out "-- " & label & " P3: another statement after the rows, before NextRecordset"
    Set rs = cn.Execute("select 1 as a select 2 as b")
    ChkE "execute"
    Do Until rs.EOF
        rs.MoveNext
    Loop
    Set nx = Nothing
    Set nx = cn.Execute("select 9 as z")
    ChkE "other execute"
    ShowRs nx, "other"
    Set nx = rs.NextRecordset
    ChkE "next"
    ShowRs nx, "rs2"

    Out "-- " & label & " P4: another statement after all the rows of a single select"
    Set rs = cn.Execute("select 1 as a")
    ChkE "execute"
    Do Until rs.EOF
        rs.MoveNext
    Loop
    Set nx = Nothing
    Set nx = cn.Execute("select 9 as z")
    ChkE "other execute"
    ShowRs nx, "other"

    Out "-- " & label & " P5: another statement after a client cursor's first result"
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "select 1 as a select 2 as b", cn, adOpenStatic, adLockReadOnly
    ChkE "open"
    Set nx = Nothing
    Set nx = cn.Execute("select 9 as z")
    ChkE "other execute"
    ShowRs nx, "other"
    Set nx = rs.NextRecordset
    ChkE "next"
    ShowRs nx, "rs2"

    Out "-- " & label & " P6: the same with a Command bound to the connection"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    Set rs = cn.Execute("select 1 as a select 2 as b")
    ChkE "execute"
    Set nx = Nothing
    Set nx = cn.Execute("select 9 as z")
    ChkE "other execute"
    ShowRs nx, "other"
    Set nx = rs.NextRecordset
    ChkE "next"
    ShowRs nx, "rs2"
    Set cmd = Nothing

    Out "-- " & label & " Q: edit in progress"
    cn.Execute "create table #nt (id int primary key, v varchar(10)) insert #nt values (1, 'a')"
    ChkE "create"
    Set rs = New ADODB.Recordset
    rs.Open "select id, v from #nt", cn, adOpenKeyset, adLockOptimistic
    ChkE "open"
    rs.Fields("v").Value = "z"
    ChkE "edit"
    Out "  EditMode " & rs.EditMode
    Set nx = rs.NextRecordset
    ChkE "next"
    Out "  after: old " & StateOf(rs) & " new " & StateOf(nx)
    If rs.State <> 0 Then rs.CancelUpdate: rs.Close
    ChkE "cancel"
    cn.Execute "drop table #nt"

    Out "-- " & label & " R: disconnected"
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "select 1 as a select 2 as b", cn, adOpenStatic, adLockBatchOptimistic
    ChkE "open"
    Set rs.ActiveConnection = Nothing
    ChkE "disconnect"
    Set nx = rs.NextRecordset
    ChkE "next"
    Out "  after: old " & StateOf(rs) & " new " & StateOf(nx)

    Out "-- " & label & " S: closed by the program"
    Set rs = New ADODB.Recordset
    rs.Open "select 1 as a select 2 as b", cn
    ChkE "open"
    rs.Close
    Set nx = rs.NextRecordset
    ChkE "next"
    Out "  after: new " & StateOf(nx)

    Out "-- " & label & " T: an empty select, NextRecordset after Nothing, after an error"
    ra = -99
    Set rs = cn.Execute("select 3 as d where 1 = 0", ra)
    ChkE "execute"
    Out "  empty select: ra " & ra & " state " & StateOf(rs)
    Set rs = cn.Execute("select 1 as a")
    Set nx = rs.NextRecordset
    ChkE "next"
    Out "  first next: " & StateOf(nx)
    Set nx = rs.NextRecordset
    ChkE "next again"
    Set rs = cn.Execute("select 1 as a raiserror('boom2', 16, 1) select 2 as b")
    ChkE "execute"
    Do Until rs.EOF
        rs.MoveNext
    Loop
    ChkE "rows"
    Set nx = Nothing
    Set nx = rs.NextRecordset
    ChkE "next"
    ShowRs nx, "after error"
    Set nx = rs.NextRecordset
    ChkE "next again"
    ShowRs nx, "after error, again"

    Set gEv.cn = Nothing
    cn.Close
    ChkE "close"
End Sub

Sub Main()
    Dim f As Integer, cn As ADODB.Connection, cs As String
    OpenOut "d_nextrs64"
    If Dir(App.Path & "\server.txt") = "" Then
        Out "SKIP no server.txt"
        CloseOut
        Exit Sub
    End If
    f = FreeFile
    Open App.Path & "\server.txt" For Input As #f
    Line Input #f, gDS
    Line Input #f, gU
    Line Input #f, gPW
    Close #f
    On Error Resume Next
    cs = "Provider=SQLOLEDB;Data Source=" & gDS & ";User ID=" & gU & ";Password=" & gPW & ";Initial Catalog=tempdb"
    Set cn = New ADODB.Connection
    cn.Open cs
    If Err.Number Then ChkE "open": CloseOut: Exit Sub
    cn.Execute "if object_id('lbnr64_p') is not null drop procedure lbnr64_p"
    cn.Execute "if object_id('lbnr64_q') is not null drop procedure lbnr64_q"
    cn.Execute "if object_id('lbnr64_r') is not null drop procedure lbnr64_r"
    cn.Execute "if object_id('lbnr64_o') is not null drop procedure lbnr64_o"
    cn.Execute "create procedure lbnr64_p @a int, @b int output as" & vbCrLf & _
        "set nocount on" & vbCrLf & "print 'p start'" & vbCrLf & "select @a as a, 'one' as s" & vbCrLf & _
        "raiserror('p info', 10, 1)" & vbCrLf & "select @a * 2 as twice" & vbCrLf & "set @b = @a + 100" & vbCrLf & _
        "print 'p end'" & vbCrLf & "return 7"
    ChkE "create p"
    cn.Execute "create procedure lbnr64_q as" & vbCrLf & "set nocount off" & vbCrLf & "create table #x (i int)" & vbCrLf & _
        "insert #x values (1)" & vbCrLf & "insert #x values (2)" & vbCrLf & "select i from #x" & vbCrLf & _
        "update #x set i = i + 10" & vbCrLf & "select i from #x" & vbCrLf & "drop table #x"
    ChkE "create q"
    cn.Execute "create procedure lbnr64_r as" & vbCrLf & "set nocount on" & vbCrLf & "print 'r1'" & vbCrLf & "print 'r2'" & vbCrLf & _
        "select 1 as a"
    ChkE "create r"
    cn.Execute "create procedure lbnr64_o @a int, @b int output as" & vbCrLf & "set nocount on" & vbCrLf & "set @b = @a + 1" & vbCrLf & "return 3"
    ChkE "create o"

    Scen "SQLOLEDB", cs
    Scen "MSDASQL", "Driver={SQL Server};Server=" & gDS & ";UID=" & gU & ";PWD=" & gPW & ";Database=tempdb"

    cn.Execute "drop procedure lbnr64_p"
    cn.Execute "drop procedure lbnr64_q"
    cn.Execute "drop procedure lbnr64_r"
    cn.Execute "drop procedure lbnr64_o"
    ChkE "drop"
    cn.Close
    Out "end"
    CloseOut
End Sub
