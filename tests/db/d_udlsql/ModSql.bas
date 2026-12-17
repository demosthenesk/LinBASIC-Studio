Attribute VB_Name = "ModSql"
Option Explicit

' d_udlsql: Data Link files (.udl) of the SQL Server provider (SQLOLEDB) against a real SQL Server: Windows and SQL
' logins, a SELECT, updates through a client and a server cursor, Execute, ConnectionString after Open, a wrong
' catalog and a wrong password. The server comes from server.txt next to the program (Data Source, SQL user,
' password, "sspi" when Windows authentication is to be tried); without it the test only writes SKIP.

Private gP As String, gDS As String, gU As String

' what depends on the server and the machine: the folder, the Data Source, the user, the Workstation ID, the name
' SQL Server gave the primary key
Private Function Cut(ByVal s As String, ByVal after As String, ByVal upto As String, ByVal repl As String) As String
    Dim i As Long, j As Long
    i = InStr(1, s, after, vbTextCompare)
    If i Then
        i = i + Len(after)
        j = InStr(i, s, upto)
        If j = 0 Then j = Len(s) + 1
        s = Left$(s, i - 1) & repl & Mid$(s, j)
    End If
    Cut = s
End Function

Private Function R(ByVal s As String) As String
    s = Replace(s, gP, "<P>", , , vbTextCompare)
    If Len(gDS) Then s = Replace(s, "Data Source=" & gDS, "Data Source=<DS>", , , vbTextCompare)
    If Len(gU) Then
        s = Replace(s, "User ID=" & gU & ";", "User ID=<U>;", , , vbTextCompare)
        s = Replace(s, "user '" & gU & "'", "user '<U>'", , , vbTextCompare)
    End If
    s = Cut(s, "Workstation ID=", ";", "<WS>")
    s = Cut(s, "constraint '", "'", "<PK>")
    R = s
End Function

Private Sub WriteUdl(ByVal fname As String, ByVal init As String)
    Dim f As Integer, b() As Byte, bom(1) As Byte
    If Dir(fname) <> "" Then Kill fname
    f = FreeFile
    Open fname For Binary As #f
    bom(0) = &HFF: bom(1) = &HFE
    Put #f, , bom
    b = "[oledb]" & vbCrLf & "; Everything after this line is an OLE DB initstring" & vbCrLf & init & vbCrLf
    Put #f, , b
    Close #f
End Sub

Private Function KeyOf(ByVal cs As String, ByVal k As String) As String
    Dim a() As String, i As Integer, p As Integer
    a = Split(cs, ";")
    For i = 0 To UBound(a)
        p = InStr(a(i), "=")
        If p > 0 Then
            If StrComp(Trim$(Left$(a(i), p - 1)), k, vbTextCompare) = 0 Then KeyOf = Mid$(a(i), p + 1): Exit Function
        End If
    Next
    KeyOf = "<none>"
End Function

Private Sub ShowCn(cn As ADODB.Connection, ByVal title As String)
    Dim cs As String
    cs = cn.ConnectionString
    Out "  " & title & ": State " & cn.State & " DefaultDatabase " & cn.DefaultDatabase & " Provider " & Left$(cn.Provider, 8)
    Out "  cs Provider=" & KeyOf(cs, "Provider") & " Initial Catalog=" & KeyOf(cs, "Initial Catalog") & _
        " User ID=" & IIf(Len(gU) > 0 And KeyOf(cs, "User ID") = gU, "<U>", KeyOf(cs, "User ID")) & " File Name=" & KeyOf(cs, "File Name") & _
        " Integrated Security=" & KeyOf(cs, "Integrated Security")
    Out "  info cs: " & R(cs)
End Sub

Private Sub ShowErr(cn As ADODB.Connection, ByVal what As String)
    Dim e As Object
    Out "  ! " & what & ": " & Err.Number & " " & R(Err.Description) & " [" & Err.Source & "]"
    For Each e In cn.Errors
        Out "    e " & e.Number & " native " & e.NativeError & " state " & e.SQLState & " [" & e.Source & "]"
    Next
    Err.Clear
End Sub

Sub Main()
    Dim f As Integer, user As String, pw As String, mode As String
    Dim cn As ADODB.Connection, rs As ADODB.Recordset, n As Long
    gP = App.Path
    OpenOut "d_udlsql"
    If Dir(gP & "\server.txt") = "" Then
        Out "SKIP no server.txt"
        CloseOut
        Exit Sub
    End If
    f = FreeFile
    Open gP & "\server.txt" For Input As #f
    Line Input #f, gDS
    Line Input #f, user
    gU = user
    Line Input #f, pw
    If Not EOF(f) Then Line Input #f, mode
    Close #f
    WriteUdl gP & "\sspi.udl", "Provider=SQLOLEDB.1;Integrated Security=SSPI;Persist Security Info=False;Initial Catalog=LbUdlTest;Data Source=" & gDS
    WriteUdl gP & "\sql.udl", "Provider=SQLOLEDB.1;Persist Security Info=True;User ID=" & user & ";Password=" & pw & ";Initial Catalog=LbUdlTest;Data Source=" & gDS
    WriteUdl gP & "\badcat.udl", "Provider=SQLOLEDB.1;Persist Security Info=True;User ID=" & user & ";Password=" & pw & ";Initial Catalog=NoSuchDbHere;Data Source=" & gDS
    WriteUdl gP & "\badpw.udl", "Provider=SQLOLEDB.1;Persist Security Info=True;User ID=" & user & ";Password=wrong" & pw & ";Initial Catalog=LbUdlTest;Data Source=" & gDS

    On Error Resume Next
    If mode = "sspi" Then
        Out "-- Windows login (sspi.udl)"
        Set cn = New ADODB.Connection
        cn.Open "File Name=" & gP & "\sspi.udl"
        If Err.Number Then ShowErr cn, "open sspi" Else ShowCn cn, "sspi": cn.Close
    End If

    Out "-- SQL login (sql.udl)"
    Set cn = New ADODB.Connection
    cn.ConnectionString = "File Name=" & gP & "\sql.udl"
    cn.Open
    If Err.Number Then ShowErr cn, "open sql": CloseOut: Exit Sub
    ShowCn cn, "sql"

    cn.Execute "DELETE FROM T", n
    Out "  delete " & n
    cn.Execute "INSERT INTO T (id, name) VALUES (1, 'one')", n: Out "  insert " & n
    cn.Execute "INSERT INTO T (id, name) VALUES (2, 'two')", n
    cn.Execute "INSERT INTO T (id, name) VALUES (3, 'three')", n
    Chk "inserts"
    cn.Execute "INSERT INTO T (id, name) VALUES (1, 'dup')"
    If Err.Number Then ShowErr cn, "duplicate key"
    cn.Execute "SELECT * FROM NoSuchTableHere"
    If Err.Number Then ShowErr cn, "no table"
    cn.Execute "SELEC 1"
    If Err.Number Then ShowErr cn, "syntax"

    Set rs = New ADODB.Recordset
    rs.Open "SELECT id, name FROM T ORDER BY id", cn, adOpenForwardOnly, adLockReadOnly
    Chk "select"
    DumpRest rs, "select"
    rs.Close

    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "SELECT id, name FROM T ORDER BY id", cn, adOpenStatic, adLockOptimistic
    Chk "client open"
    Out "  client RecordCount " & rs.RecordCount
    rs.Find "id = 2"
    rs!name = "two-c"
    rs.Update
    Chk "client update"
    rs.Close

    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseServer
    rs.Open "SELECT id, name FROM T WHERE id = 3", cn, adOpenKeyset, adLockOptimistic
    Chk "server open"
    rs!name = "three-s"
    rs.Update
    Chk "server update"
    rs.Close

    cn.Execute "UPDATE T SET name = name + '!' WHERE id <= 2", n
    Out "  update " & n
    Set rs = cn.Execute("SELECT id, name FROM T ORDER BY id")
    DumpRest rs, "after updates"
    rs.Close

    Set rs = New ADODB.Recordset
    rs.Open "SELECT COUNT(*) FROM T", "File Name=" & gP & "\sql.udl"
    Chk "recordset with File Name"
    Out "  count via Recordset.Open " & V(rs.Fields(0).Value)
    rs.Close
    cn.Close

    Out "-- wrong catalog (badcat.udl)"
    Set cn = New ADODB.Connection
    cn.Open "File Name=" & gP & "\badcat.udl"
    If Err.Number Then ShowErr cn, "open badcat" Else Out "  opened?"
    Out "-- wrong password (badpw.udl)"
    Set cn = New ADODB.Connection
    cn.Open "File Name=" & gP & "\badpw.udl"
    If Err.Number Then ShowErr cn, "open badpw" Else Out "  opened?"
    CloseOut
End Sub
