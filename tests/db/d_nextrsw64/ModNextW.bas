Attribute VB_Name = "ModNextW"
Option Explicit

' d_nextrsw64: Recordset.NextRecordset with SQLOLEDB where Linux's ODBC driver of SQL Server (FreeTDS) cannot give what
' SQL Server sends (Phase 64 part 2): the row counts of the statements in a procedure, and a PRINT in a statement
' with parameters (SQL Server runs it as a procedure) - closed recordsets of their own with SQLOLEDB. The rest of
' NextRecordset is in d_nextrs64. The server comes from server.txt next to the program (Data Source, SQL user,
' password); without it the test only writes SKIP. It makes the procedure lbnr64_q in tempdb and drops it at the end.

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

Sub Main()
    Dim f As Integer, cn As ADODB.Connection, rs As ADODB.Recordset, cmd As ADODB.Command, cs As String
    OpenOut "d_nextrsw64"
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
    Set gEv = New CEv
    Set gEv.cn = cn
    cn.Execute "if object_id('lbnr64_q') is not null drop procedure lbnr64_q"
    cn.Execute "create procedure lbnr64_q as" & vbCrLf & "set nocount off" & vbCrLf & "create table #x (i int)" & vbCrLf & _
        "insert #x values (1)" & vbCrLf & "insert #x values (2)" & vbCrLf & "select i from #x" & vbCrLf & _
        "update #x set i = i + 10" & vbCrLf & "select i from #x" & vbCrLf & "drop table #x"
    ChkE "create q"

    Batch cn, "SQLOLEDB H: procedure with row counts", "exec lbnr64_q", False

    Out "-- SQLOLEDB H2: the same as a Command (adCmdStoredProc)"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "lbnr64_q"
    cmd.CommandType = adCmdStoredProc
    Set rs = cmd.Execute
    ChkE "execute"
    ShowRs rs, "rs1"
    If Not rs Is Nothing Then Walk cn, rs, False

    Out "-- SQLOLEDB L3: Command with a parameter, PRINT"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "print 'c2' select ? as a"
    cmd.Parameters.Append cmd.CreateParameter("p1", adInteger, adParamInput, , 7)
    Set rs = cmd.Execute
    ChkE "execute"
    ShowErrs cn, "execute"
    ShowRs rs, "rs1"
    If Not rs Is Nothing Then Walk cn, rs, True
    Set cmd = Nothing

    Set gEv.cn = Nothing
    cn.Execute "drop procedure lbnr64_q"
    ChkE "drop"
    cn.Close
    Out "end"
    CloseOut
End Sub
