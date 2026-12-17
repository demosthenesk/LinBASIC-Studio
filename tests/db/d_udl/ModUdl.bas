Attribute VB_Name = "ModUdl"
Option Explicit

' d_udl: Data Link files (.udl) in ADO connection strings - "File Name=x.udl" in Connection.Open, ConnectionString,
' Recordset.Open and Command.ActiveConnection; a Unicode (UTF-16 with BOM) and an ANSI file; a relative name; keys
' given beside File Name; a missing file, a file that is not a Data Link file, one without an init string; a .udl of
' the ODBC provider (MSDASQL with the Access driver). The VB6 oracle wrote expected\d_udl.txt.

Private gP As String

' a text with the folder of the test replaced, so that the output does not depend on where it runs
Private Function R(ByVal s As String) As String
    R = Replace(s, gP, "<P>", , , vbTextCompare)
End Function

Private Sub WriteUdl(ByVal fname As String, ByVal body As String, ByVal uni As Boolean)
    Dim f As Integer, b() As Byte, bom(1) As Byte
    If Dir(fname) <> "" Then Kill fname
    f = FreeFile
    Open fname For Binary As #f
    If uni Then
        bom(0) = &HFF: bom(1) = &HFE
        Put #f, , bom
        b = body
        Put #f, , b
    Else
        Put #f, , body
    End If
    Close #f
End Sub

Private Function Udl(ByVal init As String) As String
    Udl = "[oledb]" & vbCrLf & "; Everything after this line is an OLE DB initstring" & vbCrLf & init & vbCrLf
End Function

Private Sub NewDb(ByVal p As String, ByVal rows As Long)
    Dim cat As Object, cn As ADODB.Connection, i As Long
    If Dir(p) <> "" Then Kill p
    Set cat = CreateObject("ADOX.Catalog")
    cat.Create "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p
    Set cat = Nothing
    Set cn = New ADODB.Connection
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p
    cn.Execute "CREATE TABLE T (ID LONG, Name TEXT(20))"
    For i = 1 To rows
        cn.Execute "INSERT INTO T (ID, Name) VALUES (" & i & ", 'n" & i & "')"
    Next
    cn.Close
End Sub

Private Function Rows(cn As ADODB.Connection) As String
    Dim rs As ADODB.Recordset
    On Error Resume Next
    Set rs = cn.Execute("SELECT COUNT(*) FROM T")
    Rows = CStr(rs(0).Value)
    rs.Close
End Function

' a connection opened with cs: its state, its provider, the rows of T it sees
Private Sub Try(ByVal title As String, ByVal cs As String)
    Dim cn As ADODB.Connection
    On Error Resume Next
    Out "-- " & title
    Set cn = New ADODB.Connection
    cn.Open cs
    Chk "open"
    Out "  state=" & cn.State
    If cn.State = adStateOpen Then
        Out "  provider=" & cn.Provider
        Out "  rows=" & Rows(cn)
        Chk "rows"
        Out "  has File Name=" & (InStr(1, cn.ConnectionString, "File Name", vbTextCompare) > 0)
        cn.Close
    End If
End Sub

Sub Main()
    Dim cn As ADODB.Connection, rs As ADODB.Recordset, cmd As ADODB.Command, p As String, q As String
    OpenOut "d_udl"
    On Error Resume Next
    gP = App.Path
    p = App.Path & "\udl.mdb"
    q = App.Path & "\udl2.mdb"
    NewDb p, 3
    NewDb q, 1
    Chk "make the databases"

    WriteUdl App.Path & "\u16.udl", Udl("Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & ";Persist Security Info=False"), True
    WriteUdl App.Path & "\ansi.udl", Udl("Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p), False
    WriteUdl App.Path & "\nohead.udl", "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbCrLf, False
    WriteUdl App.Path & "\empty.udl", "[oledb]" & vbCrLf & "; Everything after this line is an OLE DB initstring" & vbCrLf, True
    WriteUdl App.Path & "\junk.udl", "hello" & vbCrLf, False
    WriteUdl App.Path & "\nohead16.udl", "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbCrLf, True
    WriteUdl App.Path & "\junk16.udl", "hello" & vbCrLf, True
    WriteUdl App.Path & "\bomonly.udl", "", True
    WriteUdl App.Path & "\twoinit.udl", Udl("Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & q) & "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbCrLf, True
    WriteUdl App.Path & "\lower.udl", "[OLEDB]" & vbCrLf & "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbCrLf, True
    WriteUdl App.Path & "\capcom.udl", "[OLEDB]" & vbCrLf & "; c" & vbCrLf & "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbCrLf, True
    WriteUdl App.Path & "\nocom.udl", "[oledb]" & vbCrLf & "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbCrLf, True
    WriteUdl App.Path & "\blank.udl", "[oledb]" & vbCrLf & vbCrLf & "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbCrLf, True
    WriteUdl App.Path & "\nocrlf.udl", "[oledb]" & vbCrLf & "; c" & vbCrLf & "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p, True
    WriteUdl App.Path & "\split.udl", Udl("Provider=Microsoft.Jet.OLEDB.4.0") & "Data Source=" & p & vbCrLf, True
    WriteUdl App.Path & "\lf.udl", "[oledb]" & vbLf & "; c" & vbLf & "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p & vbLf, True
    WriteUdl App.Path & "\odbc.udl", Udl("Provider=MSDASQL.1;Persist Security Info=False;Extended Properties=""DRIVER={Microsoft Access Driver (*.mdb)};DBQ=" & p & """"), True
    Chk "write the files"

    Try "unicode", "File Name=" & App.Path & "\u16.udl"
    Try "ansi", "File Name=" & App.Path & "\ansi.udl"
    Try "lower case key", "file name=" & App.Path & "\u16.udl"
    Try "space before =", "File Name =" & App.Path & "\u16.udl"
    Try "space after =", "File Name= " & App.Path & "\u16.udl"
    Try "leading space", " File Name=" & App.Path & "\u16.udl"
    Try "trailing ;", "File Name=" & App.Path & "\u16.udl;"
    Try "quoted", "File Name=""" & App.Path & "\u16.udl"""
    Try "key after another", "Mode=Read;File Name=" & App.Path & "\u16.udl"
    Try "unicode, no [oledb] line", "File Name=" & App.Path & "\nohead16.udl"
    Try "unicode junk", "File Name=" & App.Path & "\junk16.udl"
    Try "only a BOM", "File Name=" & App.Path & "\bomonly.udl"
    Try "two init lines", "File Name=" & App.Path & "\twoinit.udl"
    Try "[OLEDB] in capitals, no comment", "File Name=" & App.Path & "\lower.udl"
    Try "[OLEDB] in capitals with a comment", "File Name=" & App.Path & "\capcom.udl"
    Try "[oledb] without a comment", "File Name=" & App.Path & "\nocom.udl"
    Try "a blank line", "File Name=" & App.Path & "\blank.udl"
    Try "no CRLF at the end", "File Name=" & App.Path & "\nocrlf.udl"
    Try "split over two lines", "File Name=" & App.Path & "\split.udl"
    Try "LF lines", "File Name=" & App.Path & "\lf.udl"
    ChDrive App.Path
    ChDir App.Path
    Try "relative", "File Name=u16.udl"
    Try "Data Source beside File Name", "File Name=" & App.Path & "\u16.udl;Data Source=" & q
    Try "Data Source before File Name", "Data Source=" & q & ";File Name=" & App.Path & "\u16.udl"
    Try "Provider beside File Name", "Provider=MSDASQL;File Name=" & App.Path & "\u16.udl"
    Try "the same Provider beside File Name", "Provider=Microsoft.Jet.OLEDB.4.0;File Name=" & App.Path & "\u16.udl"
    Try "no [oledb] line", "File Name=" & App.Path & "\nohead.udl"
    Try "only the header", "File Name=" & App.Path & "\empty.udl"
    Try "not a data link file", "File Name=" & App.Path & "\junk.udl"
    Try "missing file", "File Name=" & App.Path & "\nofile.udl"
    Try "odbc", "File Name=" & App.Path & "\odbc.udl"

    Out "-- ConnectionString property"
    Set cn = New ADODB.Connection
    cn.ConnectionString = "File Name=" & App.Path & "\u16.udl"
    Out "  before=" & R(cn.ConnectionString)
    cn.Open
    Chk "open"
    Out "  state=" & cn.State & " rows=" & Rows(cn)
    Out "  has File Name after=" & (InStr(1, cn.ConnectionString, "File Name", vbTextCompare) > 0)
    Out "  has Data Source after=" & (InStr(1, cn.ConnectionString, "Data Source=", vbTextCompare) > 0)
    Out "  provider after=" & cn.Provider
    cn.Close

    Out "-- Open with arguments"
    Set cn = New ADODB.Connection
    cn.Open "File Name=" & App.Path & "\u16.udl", "Admin", ""
    Chk "open"
    Out "  state=" & cn.State
    cn.Close

    Out "-- Recordset.Open with a connection string"
    Set rs = New ADODB.Recordset
    rs.Open "SELECT Name FROM T ORDER BY ID", "File Name=" & App.Path & "\u16.udl"
    Chk "rs.Open"
    Out "  first=" & V(rs!Name.Value)
    Out "  connection provider=" & rs.ActiveConnection.Provider
    rs.Close

    Out "-- Command.ActiveConnection as a string"
    Set cmd = New ADODB.Command
    cmd.ActiveConnection = "File Name=" & App.Path & "\u16.udl"
    Chk "ActiveConnection"
    cmd.CommandText = "SELECT COUNT(*) FROM T"
    Set rs = cmd.Execute
    Chk "Execute"
    Out "  count=" & V(rs(0).Value)
    rs.Close

    Out "-- Recordset.Open with a missing file"
    Set rs = New ADODB.Recordset
    rs.Open "SELECT Name FROM T", "File Name=" & App.Path & "\nofile.udl"
    ChkAlways "rs.Open"

    Out "end"
    CloseOut
End Sub
