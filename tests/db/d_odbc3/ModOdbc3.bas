Attribute VB_Name = "ModOdbc3"
Option Explicit

' d_odbc3: forward-only read-only recordsets of ODBC (MSDASQL) read row by row - the streaming cursor of
' LinBASIC (task #56) must give what VB6 gives: EOF, MoveFirst again, MovePrevious, a second statement while the
' first one is read, GetRows / GetString of the rest, Requery, MaxRecords, a Field kept across moves, Close.

Private Function Names(rs As ADODB.Recordset, ByVal most As Long) As String
    Dim s As String, k As Long
    Do While Not rs.EOF And k < most
        s = s & rs!Name & " "
        rs.MoveNext
        k = k + 1
    Loop
    Names = RTrim$(s)
End Function

Sub Main()
    Dim cn As ADODB.Connection, rs As ADODB.Recordset, rs2 As ADODB.Recordset, p As String, i As Long
    Dim f As ADODB.Field, g As Variant, s As String, cmd As ADODB.Command
    OpenOut "d_odbc3"
    On Error Resume Next
    p = App.Path & "\odbc3.db"
    If Dir(p) <> "" Then Kill p
    Set cn = New ADODB.Connection
    cn.Open "Driver={SQLite3 ODBC Driver};Database=" & p
    Chk "open"
    If cn.State <> adStateOpen Then
        Out "not open"
        CloseOut
        Exit Sub
    End If
    cn.Execute "CREATE TABLE T (ID INTEGER PRIMARY KEY, Name VARCHAR(20), Score DOUBLE)"
    For i = 1 To 9
        cn.Execute "INSERT INTO T (ID, Name, Score) VALUES (" & i & ", 'N" & i & "', " & Trim$(Str$(i * 1.5)) & ")"
    Next
    Chk "data"

    Out "== Execute, all rows"
    Set rs = cn.Execute("SELECT ID, Name, Score FROM T ORDER BY ID")
    Out "type=" & rs.CursorType & " lock=" & rs.LockType & " loc=" & rs.CursorLocation & " count=" & rs.RecordCount
    Out Names(rs, 100)
    Out "eof=" & rs.EOF & " bof=" & rs.BOF
    rs.MoveNext
    Chk "movenext at eof"
    Out "== MoveFirst again"
    rs.MoveFirst
    Chk "movefirst"
    Out "first=" & V(rs!ID.Value) & " eof=" & rs.EOF
    Out Names(rs, 3)
    rs.MovePrevious
    Chk "moveprevious"
    Out "at=" & V(rs!ID.Value)
    rs.Close

    Out "== Open forward-only read-only"
    Set rs = New ADODB.Recordset
    rs.Open "SELECT ID, Name FROM T ORDER BY ID", cn, adOpenForwardOnly, adLockReadOnly
    Chk "open rs"
    Out "type=" & rs.CursorType & " lock=" & rs.LockType & " count=" & rs.RecordCount & " pos=" & rs.AbsolutePosition
    Out Names(rs, 2)
    Set f = rs.Fields("Name")
    Out "field=" & V(f.Value)
    rs.MoveNext
    Out "field after move=" & V(f.Value)
    g = rs.Bookmark
    Chk "bookmark"

    Out "== another statement while it is read"
    Set rs2 = cn.Execute("SELECT COUNT(*) AS N FROM T")
    Chk "second"
    Out "count=" & V(rs2!N.Value)
    rs2.Close
    Out Names(rs, 100)
    Out "eof=" & rs.EOF
    rs.Close

    Out "== GetRows of the rest"
    Set rs = cn.Execute("SELECT ID, Name FROM T ORDER BY ID")
    rs.MoveNext: rs.MoveNext
    g = rs.GetRows
    Chk "getrows"
    Out "rows=" & (UBound(g, 2) - LBound(g, 2) + 1) & " first=" & V(g(0, 0)) & " last=" & V(g(1, UBound(g, 2)))
    Out "eof=" & rs.EOF
    rs.Close
    Set rs = cn.Execute("SELECT Name FROM T ORDER BY ID")
    rs.MoveNext
    s = rs.GetString(adClipString, 3, ",", ";")
    Chk "getstring"
    Out "getstring=" & s & " eof=" & rs.EOF
    Out Names(rs, 100)
    rs.Close

    Out "== Requery in the middle"
    Set rs = New ADODB.Recordset
    rs.Open "SELECT ID FROM T ORDER BY ID", cn
    rs.MoveNext: rs.MoveNext: rs.MoveNext
    Out "at=" & V(rs!ID.Value)
    rs.Requery
    Chk "requery"
    Out "after requery=" & V(rs!ID.Value)
    i = 0
    Do While Not rs.EOF
        i = i + 1
        rs.MoveNext
    Loop
    Out "rows=" & i
    rs.Close

    Out "== MaxRecords"
    Set rs = New ADODB.Recordset
    rs.MaxRecords = 4
    rs.Open "SELECT ID, Name FROM T ORDER BY ID", cn, adOpenForwardOnly, adLockReadOnly
    Out Names(rs, 100)
    rs.Close

    Out "== Move and MoveLast"
    Set rs = cn.Execute("SELECT ID FROM T ORDER BY ID")
    rs.Move 3
    Chk "move 3"
    Out "at=" & V(rs!ID.Value)
    rs.MoveLast
    Chk "movelast"
    Out "last=" & V(rs!ID.Value)
    rs.Close

    Out "== Command.Execute"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "SELECT ID FROM T WHERE ID > ? ORDER BY ID"
    cmd.Parameters.Append cmd.CreateParameter("p", adInteger, adParamInput, , 4)
    Set rs = cmd.Execute
    Chk "cmd"
    s = ""
    Do While Not rs.EOF
        s = s & rs!ID & " "
        rs.MoveNext
    Loop
    Out RTrim$(s)
    rs.Close

    Out "== the connection closed while it is read"
    Set rs = cn.Execute("SELECT ID, Name FROM T ORDER BY ID")
    rs.MoveNext
    cn.Close
    Chk "close cn"
    Out "rs state=" & rs.State
    Out "at=" & V(rs!ID.Value)
    Chk "read after close"
    rs.MoveNext
    Chk "move after close"
    Set rs = Nothing
    CloseOut
End Sub
