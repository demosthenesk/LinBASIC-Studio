Attribute VB_Name = "ModJetDef"
Option Explicit
' Phase 32 (the Table Designer of Jet): DEFAULT in the DDL of Jet 4 through ADO - CREATE TABLE, ALTER TABLE ADD,
' ALTER COLUMN .. SET DEFAULT / DROP DEFAULT; the DefaultValue DAO reads, the rows that take the defaults.
Private gF As Integer

Private Sub Out(ByVal s As String)
    Print #gF, s
End Sub

Private Sub Ex(ByVal cn As ADODB.Connection, ByVal sql As String)
    On Error Resume Next
    cn.Execute sql, , adExecuteNoRecords
    If Err.Number Then Out "  ! " & sql & ": " & Hex$(Err.Number) & " " & Err.Description: Err.Clear Else Out "  ok " & sql
End Sub

Private Sub Defaults(ByVal path As String)
    Dim db As DAO.Database, f As DAO.Field
    Set db = DBEngine.OpenDatabase(path)
    For Each f In db.TableDefs("T1").Fields
        Out "  " & f.Name & " type " & f.Type & " size " & f.Size & " required " & f.Required & " default [" & f.DefaultValue & "]"
    Next
    db.Close
End Sub

Private Sub Rows(ByVal cn As ADODB.Connection)
    Dim rs As ADODB.Recordset, s As String, i As Integer
    Set rs = cn.Execute("SELECT ID, Nm, N, Q FROM T1 ORDER BY ID")
    Do While Not rs.EOF
        s = ""
        For i = 0 To rs.Fields.Count - 1
            If IsNull(rs.Fields(i).Value) Then s = s & " <null>" Else s = s & " " & rs.Fields(i).Value
        Next
        Out "  row" & s
        rs.MoveNext
    Loop
End Sub

Sub Main()
    Dim path As String, cn As ADODB.Connection
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    gF = FreeFile
    Open App.Path & "\expected\d_jetdef32.txt" For Output As #gF
    path = App.Path & "\jetdef32.mdb"
    If Dir(path) <> "" Then Kill path
    DBEngine.CreateDatabase(path, dbLangGeneral).Close
    Set cn = New ADODB.Connection
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & path
    Out "create"
    Ex cn, "CREATE TABLE T1 (ID COUNTER CONSTRAINT PK_T1 PRIMARY KEY, Nm TEXT(20) NOT NULL DEFAULT 'abc', N INTEGER DEFAULT 5)"
    Ex cn, "ALTER TABLE T1 ADD COLUMN Q SMALLINT DEFAULT 7"
    Ex cn, "INSERT INTO T1 (N) VALUES (1)"
    cn.Close
    Defaults path
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & path
    Out "alter"
    Ex cn, "ALTER TABLE T1 ALTER COLUMN N SET DEFAULT 9"
    Ex cn, "ALTER TABLE T1 ALTER COLUMN Q DROP DEFAULT"
    Ex cn, "ALTER TABLE T1 ALTER COLUMN Nm TEXT(30) DEFAULT 'zz'"
    Ex cn, "INSERT INTO T1 (Q) VALUES (2)"
    Ex cn, "INSERT INTO T1 (Nm, N) VALUES ('x', 3)"
    Rows cn
    cn.Close
    Defaults path
    Close #gF
End Sub
