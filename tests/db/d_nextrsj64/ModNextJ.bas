Attribute VB_Name = "ModNextJ"
Option Explicit

' d_nextrsj64: Recordset.NextRecordset with the providers that give one result per command (Phase 64 part 2): Jet
' (Microsoft.Jet.OLEDB.4.0) and the Access ODBC driver through MSDASQL on BIBLIO.MDB (a copy), a recordset of
' the program (Fields.Append).

Private Function B(ByVal x As Boolean) As String
    If x Then B = "T" Else B = "F"
End Function

Private Sub ChkE(ByVal what As String)
    If Err.Number <> 0 Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
        Err.Clear
    End If
End Sub

Private Function StateOf(rs As ADODB.Recordset) As String
    If rs Is Nothing Then StateOf = "Nothing" Else StateOf = CStr(rs.State)
End Function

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
    s = "    fields"
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name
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
        If n > 5 Or Err.Number <> 0 Then Exit Do
    Loop
    ChkE title & " rows"
    Out "    rows " & n
End Sub

Private Sub NextOf(rs As ADODB.Recordset, ByVal title As String)
    Dim nx As ADODB.Recordset, ra As Long
    On Error Resume Next
    ra = -99
    Set nx = rs.NextRecordset(ra)
    ChkE title & " next"
    Out "  " & title & " next: ra " & ra & " old " & StateOf(rs) & " new " & StateOf(nx) & " same " & B(nx Is rs)
    If Not nx Is Nothing Then ShowRs nx, title & " rs2"
End Sub

Private Sub Provider(ByVal label As String, ByVal cs As String)
    Dim cn As ADODB.Connection, rs As ADODB.Recordset, ra As Long
    On Error Resume Next
    Out "==== " & label
    Set cn = New ADODB.Connection
    cn.Open cs
    If Err.Number Then ChkE "open": Exit Sub

    Out "-- execute a select"
    ra = -99
    Set rs = cn.Execute("select top 2 Au_ID, Author from Authors order by Au_ID", ra)
    ChkE "execute"
    Out "  execute: ra " & ra
    ShowRs rs, "rs1"
    NextOf rs, "A"

    Out "-- execute without rows"
    ra = -99
    Set rs = cn.Execute("update Authors set Author = Author where Au_ID = -1", ra)
    ChkE "execute"
    Out "  execute: ra " & ra & " state " & StateOf(rs)
    NextOf rs, "B"

    Out "-- two statements"
    Set rs = cn.Execute("select 1 as a; select 2 as b")
    ChkE "execute"
    Out "  state " & StateOf(rs)

    Out "-- client cursor"
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "select top 1 Au_ID from Authors order by Au_ID", cn, adOpenStatic, adLockOptimistic
    ChkE "open"
    NextOf rs, "C"

    Out "-- server keyset"
    Set rs = New ADODB.Recordset
    rs.Open "select top 1 Au_ID from Authors order by Au_ID", cn, adOpenKeyset, adLockReadOnly
    ChkE "open"
    NextOf rs, "D"

    Out "-- closed by the program"
    Set rs = New ADODB.Recordset
    rs.Open "select top 1 Au_ID from Authors", cn
    ChkE "open"
    rs.Close
    NextOf rs, "E"
    cn.Close
End Sub

Sub Main()
    Dim rs As ADODB.Recordset
    On Error Resume Next
    OpenOut "d_nextrsj64"
    Provider "Jet", "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "\BIBLIO.MDB"
    Provider "MSDASQL Access", "Driver={Microsoft Access Driver (*.mdb)};DBQ=" & App.Path & "\BIBLIO.MDB"

    Out "==== a recordset of the program"
    Set rs = New ADODB.Recordset
    rs.Fields.Append "n", adInteger
    rs.Open
    ChkE "open"
    rs.AddNew "n", 1
    rs.Update
    NextOf rs, "F"

    Out "==== a recordset saved and opened again (MSPersist)"
    Set rs = New ADODB.Recordset
    rs.Fields.Append "n", adInteger
    rs.Open
    rs.AddNew "n", 1
    rs.Update
    If Dir(App.Path & "\nx.xml") <> "" Then Kill App.Path & "\nx.xml"
    rs.Save App.Path & "\nx.xml", 1
    ChkE "save"
    Set rs = New ADODB.Recordset
    rs.Open App.Path & "\nx.xml", "Provider=MSPersist", , , adCmdFile
    ChkE "open"
    NextOf rs, "P"

    Out "end"
    CloseOut
End Sub
