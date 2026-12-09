Attribute VB_Name = "ModXtab"
Option Explicit
' Phase 26: crosstab queries (TRANSFORM ... SELECT ... GROUP BY ... PIVOT ... [IN (...)]) of Jet: the columns (their
' names, order and types), the rows, Null, the errors; DAO (OpenRecordset, QueryDefs, CreateQueryDef, Parameters,
' the SQL Jet keeps) and ADO (Jet OLEDB 4.0) on a Jet 4 and a Jet 3 database made here.

Private Sub NoCopy(ByVal p As String)
    On Error Resume Next
    Kill p
    Kill p & ".lbdb"
    Err.Clear
End Sub

Private Sub Fill(db As DAO.Database)
    Dim r As Variant, i As Integer
    db.Execute "CREATE TABLE Sales (ID COUNTER PRIMARY KEY, Region TEXT(20), Product TEXT(20), Qty LONG, " & _
               "Price CURRENCY, SaleDate DATETIME, Amount DOUBLE, Flag BIT)"
    r = Array( _
        "'East','Apple',10,1.5,#2026-01-15#,15.25,True", _
        "'East','Pear',5,2.25,#2026-01-20#,11.5,False", _
        "'West','Apple',7,1.5,#2026-02-03#,10.5,True", _
        "'west','Plum',3,3,#2026-02-14#,9,False", _
        "'East','Apple',4,1.75,#2026-03-01#,7,True", _
        "'North','Pear',8,2,#2026-03-09#,16,False", _
        "'North',Null,2,1,#2026-03-10#,2,True", _
        "Null,'Apple',6,1.5,#2026-01-28#,9,False", _
        "'West','Pear',Null,2.5,#2026-02-20#,Null,True", _
        "'South','Plum',9,3.25,Null,29.25,False", _
        "'East','plum',1,3,#2026-02-02#,3,True", _
        "'South','Apple',12,1.25,#2026-03-30#,15,False")
    For i = 0 To UBound(r)
        db.Execute "INSERT INTO Sales (Region, Product, Qty, Price, SaleDate, Amount, Flag) VALUES (" & r(i) & ")"
    Next
End Sub

Private Sub Q(db As DAO.Database, ByVal title As String, ByVal sql As String)
    Dim rs As DAO.Recordset
    On Error Resume Next
    Set rs = db.OpenRecordset(sql)
    If Err.Number <> 0 Then
        Out "-- " & title
        Chk "open"
        Exit Sub
    End If
    DumpRs rs, title
    Chk "dump"
    rs.Close
End Sub

Private Sub Series(db As DAO.Database)
    Q db, "sum by region / product", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Q db, "count(*)", "TRANSFORM Count(*) AS N SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Q db, "count(qty)", "TRANSFORM Count(Qty) SELECT Product FROM Sales GROUP BY Product PIVOT Region"
    Q db, "avg price", "TRANSFORM Avg(Price) SELECT Product FROM Sales GROUP BY Product PIVOT Region"
    Q db, "first", "TRANSFORM First(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Q db, "last", "TRANSFORM Last(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Q db, "min amount", "TRANSFORM Min(Amount) SELECT Region FROM Sales GROUP BY Region PIVOT Flag"
    Q db, "max date", "TRANSFORM Max(SaleDate) SELECT Product FROM Sales GROUP BY Product PIVOT Region"
    Q db, "pivot number", "TRANSFORM Sum(Amount) SELECT Region FROM Sales GROUP BY Region PIVOT Qty"
    Q db, "pivot month", "TRANSFORM Sum(Qty) SELECT Product FROM Sales GROUP BY Product PIVOT Month(SaleDate)"
    Q db, "pivot date", "TRANSFORM Sum(Qty) SELECT Region FROM Sales WHERE Qty > 6 GROUP BY Region PIVOT SaleDate"
    Q db, "pivot format", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Format(SaleDate, ""yyyy-mm"")"
    Q db, "pivot in", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product IN (""Plum"", ""Apple"", ""Kiwi"")"
    Q db, "pivot in numbers", "TRANSFORM Count(*) SELECT Region FROM Sales GROUP BY Region PIVOT Month(SaleDate) IN (3, 1, 12)"
    Q db, "where order by", "TRANSFORM Sum(Qty) SELECT Region FROM Sales WHERE Flag = True GROUP BY Region ORDER BY Region DESC PIVOT Product"
    Q db, "having", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region HAVING Sum(Qty) > 10 PIVOT Product"
    Q db, "two row headings", "TRANSFORM Sum(Qty) AS S SELECT Region, Month(SaleDate) AS M FROM Sales GROUP BY Region, Month(SaleDate) PIVOT Product"
    Q db, "row total", "TRANSFORM Sum(Qty) SELECT Region, Sum(Qty) AS Total, Count(*) AS N FROM Sales GROUP BY Region PIVOT Product"
    Q db, "expression", "TRANSFORM Sum(Qty * Price) AS V SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Q db, "value as text", "TRANSFORM First(Product & '') SELECT Region FROM Sales GROUP BY Region PIVOT Flag"
    Q db, "alias row heading", "TRANSFORM Sum(Qty) SELECT Region AS R FROM Sales GROUP BY Region PIVOT Product"
    Q db, "pivot alias", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product AS P"
    Q db, "semicolon", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product;"
    Q db, "brackets", "TRANSFORM Sum([Qty]) SELECT [Sales].[Region] FROM [Sales] GROUP BY [Sales].[Region] PIVOT [Sales].[Product]"
    ' errors
    Q db, "no pivot", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region"
    Q db, "no aggregate", "TRANSFORM Qty SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Q db, "no group by", "TRANSFORM Sum(Qty) SELECT Region FROM Sales PIVOT Product"
    Q db, "not grouped", "TRANSFORM Sum(Qty) SELECT Region, Product FROM Sales GROUP BY Region PIVOT Product"
    Q db, "bad column", "TRANSFORM Sum(Nope) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Q db, "in empty", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product IN ()"
End Sub

Private Sub Daos(db As DAO.Database, ByVal tag As String)
    Dim rs As DAO.Recordset, qd As DAO.QueryDef
    On Error Resume Next
    Out "== " & tag
    Series db
    ' the recordset: its type, updatable, Edit, RecordCount
    Set rs = db.OpenRecordset("TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product")
    Out "-- recordset type=" & rs.Type & " updatable=" & rs.Updatable
    rs.MoveLast
    Out "  RecordCount " & rs.RecordCount
    rs.MoveFirst
    rs.Edit
    Chk "edit"
    rs.AddNew
    Chk "addnew"
    Set rs = db.OpenRecordset("TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", dbOpenDynaset)
    Chk "dynaset"
    Out "  dynaset type=" & rs.Type & " updatable=" & rs.Updatable
    Set rs = db.OpenRecordset("TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", dbOpenSnapshot)
    Chk "snapshot"
    Out "  snapshot type=" & rs.Type
    Set rs = db.OpenRecordset("TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", dbOpenForwardOnly)
    Chk "forwardonly"
    Out "  forwardonly type=" & rs.Type
    ' a stored query: CreateQueryDef, its Type and SQL, OpenRecordset by name, as the source of another query
    Set qd = db.CreateQueryDef("qXtab", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product")
    Chk "createquerydef"
    Out "-- querydef type=" & qd.Type & " updatable=" & qd.Updatable
    Out "  sql=" & Replace(Replace(qd.SQL, vbCr, "\r"), vbLf, "\n")
    Out "  fields " & qd.Fields.Count
    DumpRs db.OpenRecordset("qXtab"), "stored by name"
    Chk "stored"
    DumpRs db.QueryDefs("qXtab").OpenRecordset(), "querydef.OpenRecordset"
    Chk "qd.open"
    DumpRs db.OpenRecordset("SELECT * FROM qXtab WHERE Region <> 'West' ORDER BY Region"), "select from the crosstab"
    Chk "select from"
    ' parameters
    Set qd = db.CreateQueryDef("qParam", "PARAMETERS pMin Long; TRANSFORM Sum(Qty) SELECT Region FROM Sales " & _
                               "WHERE Qty >= pMin GROUP BY Region PIVOT Product")
    Chk "param querydef"
    Out "-- parameters " & qd.Parameters.Count & " " & qd.Parameters(0).Name & "/" & qd.Parameters(0).Type & " qtype=" & qd.Type
    qd.Parameters("pMin") = 6
    DumpRs qd.OpenRecordset(), "pMin = 6"
    Chk "param open"
    qd.Parameters("pMin") = 100
    DumpRs qd.OpenRecordset(), "pMin = 100"
    Chk "param open 2"
    Set qd = db.CreateQueryDef("", "TRANSFORM Sum(Qty) SELECT Region FROM Sales WHERE Product = [Which?] GROUP BY Region PIVOT Month(SaleDate)")
    Chk "temp querydef"
    qd.Parameters(0) = "Apple"
    DumpRs qd.OpenRecordset(), "temporary with [Which?]"
    Chk "temp open"
    ' a crosstab that cannot be made stored: Execute
    db.Execute "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    Chk "execute"
    ' the stored query read again from the file
    Out "  stored type again " & db.QueryDefs("qXtab").Type & " " & db.QueryDefs("qParam").Type
End Sub

Private Sub DumpAdo(rs As ADODB.Recordset, ByVal title As String)
    Dim i As Integer, s As String, n As Long
    Out "-- ado " & title
    s = "  cols:"
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & "/" & rs.Fields(i).Type
    Next
    Out s
    Do Until rs.EOF
        s = " "
        For i = 0 To rs.Fields.Count - 1
            s = s & " " & V(rs.Fields(i).Value)
        Next
        Out s
        n = n + 1
        rs.MoveNext
    Loop
    Out "  rows " & n
End Sub

Private Sub Ados(ByVal p As String)
    Dim cn As New ADODB.Connection, rs As ADODB.Recordset, cmd As New ADODB.Command
    On Error Resume Next
    Out "== ado (Jet OLEDB 4.0)"
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p
    Chk "open connection"
    Set rs = New ADODB.Recordset
    rs.Open "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", cn, adOpenStatic, adLockReadOnly
    Chk "open"
    DumpAdo rs, "sum by region / product"
    rs.Close
    Set rs = New ADODB.Recordset
    rs.Open "TRANSFORM Avg(Price) SELECT Product FROM Sales GROUP BY Product PIVOT Format(SaleDate, ""yyyy-mm"")", cn, adOpenKeyset, adLockOptimistic
    Chk "open keyset"
    Out "  supports update " & rs.Supports(adUpdate) & " addnew " & rs.Supports(adAddNew)
    DumpAdo rs, "avg by month"
    rs.MoveFirst
    rs.Fields(1).Value = 1
    Chk "assign"
    rs.Close
    Set rs = cn.Execute("qXtab")
    Chk "execute stored"
    DumpAdo rs, "stored qXtab"
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "qParam"
    cmd.CommandType = adCmdStoredProc
    Set rs = cmd.Execute(, Array(5))
    Chk "param command"
    DumpAdo rs, "qParam 5"
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "TRANSFORM Count(*) SELECT Region FROM Sales GROUP BY Region PIVOT Product IN (""Plum"", ""Apple"")", cn, adOpenStatic, adLockBatchOptimistic
    Chk "client"
    Out "  client recordcount " & rs.RecordCount
    DumpAdo rs, "client cursor"
    Set rs = cn.Execute("TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region")
    Chk "ado no pivot"
    cn.Close
End Sub

Sub Main()
    Dim p As String, p3 As String, db As DAO.Database
    OpenOut "d_xtab26"
    On Error Resume Next
    p = App.Path & "\xtab4.mdb": p3 = App.Path & "\xtab3.mdb"
    NoCopy p: NoCopy p3
    Set db = DBEngine.CreateDatabase(p, dbLangGeneral, dbVersion40)
    Chk "create jet 4"
    Fill db
    Chk "fill jet 4"
    Daos db, "jet 4 (dbVersion40)"
    db.Close
    Set db = DBEngine.CreateDatabase(p3, dbLangGeneral, dbVersion30)
    Chk "create jet 3"
    Fill db
    Chk "fill jet 3"
    Daos db, "jet 3 (dbVersion30)"
    db.Close
    ' the stored queries from the file, opened again
    Set db = DBEngine.OpenDatabase(p)
    Out "== reopened"
    Out "  qXtab type " & db.QueryDefs("qXtab").Type & " sql=" & Replace(Replace(db.QueryDefs("qXtab").SQL, vbCr, "\r"), vbLf, "\n")
    DumpRs db.OpenRecordset("qXtab"), "reopened qXtab"
    Chk "reopened"
    db.Close
    Ados p
    Out "done"
    CloseOut
End Sub
