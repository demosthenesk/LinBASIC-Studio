Attribute VB_Name = "ModXtabB"
Option Explicit
' Phase 26 (2): crosstab queries of Jet -- the Type of a QueryDef after QueryDefs.Refresh and after a transaction,
' Requery after the rows changed (a crosstab, a query of a saved crosstab), a saved crosstab with parameters in the
' FROM of another query; ADO client cursors on a crosstab (Update, UpdateBatch, Resync, Requery), a query of saved
' crosstabs through ADO.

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


Private Sub DumpAdo(rs As ADODB.Recordset, ByVal title As String)
    Dim i As Integer, s As String, n As Long
    Out "-- ado " & title
    s = "  cols:"
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & "/" & rs.Fields(i).Type
    Next
    Out s
    If rs.BOF And rs.EOF Then Out "  (empty)": Exit Sub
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

Private Sub Daos(db As DAO.Database)
    Dim qd As DAO.QueryDef, rs1 As DAO.Recordset, rs2 As DAO.Recordset, rs As DAO.Recordset
    On Error Resume Next
    Out "== types"
    Set qd = db.CreateQueryDef("qX", "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product")
    Chk "create qX"
    Out "  created " & qd.Type
    Set qd = db.CreateQueryDef("qS", "SELECT Region, Qty FROM Sales")
    Out "  select created " & qd.Type
    db.QueryDefs.Refresh
    Chk "refresh"
    Out "  after refresh " & db.QueryDefs("qX").Type & " " & db.QueryDefs("qS").Type
    DBEngine.Workspaces(0).BeginTrans
    db.Execute "UPDATE Sales SET Qty = Qty + 0 WHERE ID = 1"
    DBEngine.Workspaces(0).CommitTrans
    Chk "transaction"
    Out "  after commit " & db.QueryDefs("qX").Type
    db.QueryDefs.Refresh
    Out "  after commit and refresh " & db.QueryDefs("qX").Type
    For Each qd In db.QueryDefs
        If Left$(qd.Name, 1) = "q" Then Out "  each " & qd.Name & " " & qd.Type
    Next
    Out "== requery"
    Set rs1 = db.OpenRecordset("TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product")
    Set rs2 = db.OpenRecordset("SELECT * FROM qX ORDER BY Region")
    Chk "open"
    db.Execute "INSERT INTO Sales (Region, Product, Qty) VALUES ('East', 'Kiwi', 50)"
    db.Execute "UPDATE Sales SET Qty = 100 WHERE ID = 2"
    Chk "change"
    DumpRs rs1, "crosstab before requery"
    rs1.Requery
    Chk "requery 1"
    DumpRs rs1, "crosstab after requery"
    DumpRs rs2, "select from qX before requery"
    rs2.Requery
    Chk "requery 2"
    DumpRs rs2, "select from qX after requery"
    Out "== parameters in the from"
    Set qd = db.CreateQueryDef("qP", "PARAMETERS pMin Long; TRANSFORM Sum(Qty) SELECT Region FROM Sales " & _
                               "WHERE Qty >= pMin GROUP BY Region PIVOT Product")
    Chk "create qP"
    Set rs = db.OpenRecordset("SELECT * FROM qP")
    Chk "open select from qP"
    Set qd = db.CreateQueryDef("", "SELECT * FROM qP WHERE Region <> 'West'")
    Chk "temp qd"
    Out "  params " & qd.Parameters.Count
    If qd.Parameters.Count > 0 Then Out "  param " & qd.Parameters(0).Name & "/" & qd.Parameters(0).Type
    qd.Parameters("pMin") = 6
    Chk "set pMin"
    Set rs = qd.OpenRecordset()
    Chk "open temp qd"
    DumpRs rs, "select from qP, pMin 6"
    Chk "dump"
    Set qd = db.CreateQueryDef("qPS", "SELECT Region, Apple FROM qP")
    Chk "create qPS"
    Out "  qPS params " & qd.Parameters.Count & " type " & qd.Type
End Sub

Private Function Cnt(cn As ADODB.Connection, ByVal w As String) As String
    Dim r As ADODB.Recordset
    Set r = cn.Execute("SELECT Count(*) FROM Sales" & w)
    Cnt = r.Fields(0).Value
End Function

Private Sub Ados(ByVal p As String)
    Dim cn As New ADODB.Connection, rs As ADODB.Recordset, cmd As ADODB.Command
    On Error Resume Next
    Out "== ado"
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p
    Chk "open connection"
    ' a client cursor, batch optimistic: a change, Update, UpdateBatch, Resync, CancelBatch, Requery
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", cn, adOpenStatic, adLockBatchOptimistic
    Chk "open batch"
    rs.MoveFirst
    rs.MoveNext
    Out "  first value " & V(rs.Fields(1).Value) & " " & rs.Fields(1).Name & " status " & rs.Status
    rs.Fields(1).Value = 99
    Chk "assign"
    Out "  assigned " & V(rs.Fields(1).Value) & " editmode " & rs.EditMode
    rs.Update
    Chk "update"
    Out "  updated " & V(rs.Fields(1).Value) & " editmode " & rs.EditMode & " status " & rs.Status
    rs.UpdateBatch
    Chk "updatebatch"
    Out "  after updatebatch " & V(rs.Fields(1).Value) & " status " & rs.Status
    rs.Resync
    Chk "resync"
    Out "  after resync " & V(rs.Fields(1).Value)
    rs.CancelBatch
    Chk "cancelbatch"
    Out "  after cancelbatch " & V(rs.Fields(1).Value)
    rs.Requery
    Chk "requery"
    rs.MoveFirst
    rs.MoveNext
    Out "  after requery " & V(rs.Fields(1).Value)
    rs.Close
    ' a client cursor, optimistic: Update, then Resync
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", cn, adOpenStatic, adLockOptimistic
    Chk "open optimistic"
    rs.MoveFirst
    rs.MoveNext
    rs.Fields(1).Value = 77
    rs.Update
    Chk "update 2"
    Out "  optimistic updated " & V(rs.Fields(1).Value)
    rs.Resync adAffectCurrent
    Chk "resync 2"
    Out "  optimistic after resync " & V(rs.Fields(1).Value)
    Out "  sales " & Cnt(cn, "") & " east " & Cnt(cn, " WHERE Region = 'East'")
    rs.Delete
    Chk "delete"
    Out "  after delete recordcount " & rs.RecordCount & " sales " & Cnt(cn, "") & " east " & Cnt(cn, " WHERE Region = 'East'")
    rs.Close
    ' AddNew alone
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", cn, adOpenStatic, adLockOptimistic
    Chk "open 3"
    Out "  recordcount " & rs.RecordCount
    rs.AddNew
    Chk "addnew"
    Out "  addnew editmode " & rs.EditMode
    rs.Fields(0).Value = "Zed"
    Chk "addnew value"
    rs.Fields(2).Value = 5
    Chk "addnew value 2"
    rs.Update
    Chk "addnew update"
    Out "  after addnew recordcount " & rs.RecordCount & " sales " & Cnt(cn, "") & " zed " & Cnt(cn, " WHERE Region = 'Zed'") & " editmode " & rs.EditMode
    rs.CancelUpdate
    rs.Close
    ' a change and Update of a row heading
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product", cn, adOpenStatic, adLockOptimistic
    rs.MoveLast
    Out "  last " & V(rs.Fields(0).Value)
    rs.Fields(0).Value = "Westish"
    rs.Update
    Chk "heading update"
    Out "  heading " & V(rs.Fields(0).Value) & " west " & Cnt(cn, " WHERE Region = 'West'") & " westish " & Cnt(cn, " WHERE Region = 'Westish'")
    rs.Close
    ' queries of saved crosstabs
    Out "  sales at the end " & Cnt(cn, "")
    Set rs = cn.Execute("SELECT * FROM qX WHERE Region <> 'West'")
    Chk "select from qX"
    DumpAdo rs, "select from qX"
    Set cmd = New ADODB.Command
    Set cmd.ActiveConnection = cn
    cmd.CommandText = "SELECT * FROM qP"
    Set rs = cmd.Execute(, Array(6))
    Chk "select from qP (6)"
    DumpAdo rs, "select from qP 6"
    Set rs = cn.Execute("SELECT * FROM qP")
    Chk "select from qP no value"
    Set rs = cn.Execute("qPS")
    Chk "qPS by name"
    cn.Close
End Sub

Sub Main()
    Dim p As String, db As DAO.Database
    OpenOut "d_xtab26b"
    On Error Resume Next
    p = App.Path & "\xtabb.mdb"
    NoCopy p
    Set db = DBEngine.CreateDatabase(p, dbLangGeneral, dbVersion40)
    Chk "create"
    Fill db
    Chk "fill"
    Daos db
    db.Close
    Set db = DBEngine.OpenDatabase(p)
    Out "== reopened"
    Out "  qX " & db.QueryDefs("qX").Type & " qP " & db.QueryDefs("qP").Type & " qPS " & db.QueryDefs("qPS").Type & " qS " & db.QueryDefs("qS").Type
    db.Close
    Ados p
    Out "done"
    CloseOut
End Sub
