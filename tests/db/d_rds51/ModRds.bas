Attribute VB_Name = "ModRds"
Option Explicit
' Phase 51 test d_rds51: Remote Data Services, what Phase 41 left out - https:// servers, the handler of the server
' (MSDFMAP.Handler and its customization file: [connect], [sql], [userlist], [logs]), asynchronous Refresh and
' SubmitChanges (ExecuteOptions = adcExecAsync: ReadyState, onreadystatechange, Cancel) and business objects
' (DataSpace.CreateObject of a class of an ActiveX DLL on the server: LbRds51Biz.Orders).
' VB6 with RDS 6.0 (MDAC 2.8) on Windows 7, IIS 7.5 with msadcs.dll on http://...:80 and https://...:443.
' Command$: "" everything (the handler not required: HandlerRequired 0), "safe" (HandlerRequired 1, DefaultHandler
' MSDFMAP.Handler), "untrusted" (a certificate the client does not trust), "makedb" (only the database)
Public gF As Integer
Private CN As String                ' the connection string of the server (its folder: RDS51_DBDIR)
Private SRV As String               ' http://host:port
Private SSL As String               ' https://host:port
Private BADNAME As String           ' https:// of a name the certificate does not have
Private DBDIR As String

Public Sub Out(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then Out "  err " & lbl & ": " & Err.Number & " [" & Replace(Err.Description, DBDIR, "<path>") & "] [" & Err.Source & "]"
    Err.Clear
End Sub

Private Function V(x As Variant) As String
    Dim i As Long
    If IsObject(x) Then
        If x Is Nothing Then V = "Nothing" Else V = "O" & TypeName(x)
        Exit Function
    End If
    If IsArray(x) Then
        V = "("
        For i = LBound(x) To UBound(x)
            V = V & IIf(i > LBound(x), ",", "") & V(x(i))
        Next
        V = V & ")"
        Exit Function
    End If
    Select Case VarType(x)
    Case vbNull: V = "Null"
    Case vbEmpty: V = "Empty"
    Case vbString: V = "'" & x & "'"
    Case vbBoolean: V = IIf(x, "True", "False")
    Case vbDate: V = Format$(x, "yyyy-mm-dd")
    Case vbCurrency: V = "C" & Trim$(Str$(x))
    Case Else: V = TypeName(x) & " " & Trim$(Str$(x))
    End Select
End Function

Private Sub Rows(rs As Object, ByVal lbl As String)
    Dim s As String, f As Object, n As Long
    On Error Resume Next
    If rs Is Nothing Then Out "  " & lbl & ": Nothing": Exit Sub
    s = "  " & lbl & ": count=" & rs.RecordCount
    If rs.State = 0 Then Out s & " closed": E lbl: Exit Sub
    Out s
    If Not (rs.BOF And rs.EOF) Then rs.MoveFirst
    Do While Not rs.EOF And n < 20
        s = "   "
        For Each f In rs.Fields
            s = s & " " & V(f.Value)
        Next
        Out s
        rs.MoveNext
        n = n + 1
    Loop
    E lbl
End Sub

Private Sub Shape(rs As Object, ByVal lbl As String)
    Dim f As Object, s As String
    On Error Resume Next
    If rs Is Nothing Then Out "  " & lbl & ": Nothing": Exit Sub
    Out "  " & lbl & ": " & TypeName(rs) & " state=" & rs.State & " loc=" & rs.CursorLocation & " cur=" & rs.CursorType & _
        " lock=" & rs.LockType & " fields=" & rs.Fields.Count
    For Each f In rs.Fields
        s = s & " " & f.Name & ":" & f.Type & "/" & f.DefinedSize & "/" & Hex$(f.Attributes)
    Next
    Out "   " & s
    E lbl
End Sub

' DoEvents until the DataControl is complete (ReadyState 4) or ms go by; then its events (half a second more)
Private Function WaitDone(dc As RDS.DataControl, ByVal ms As Long) As Long
    Dim t As Single, n As Long
    t = Timer
    Do
        If dc.ReadyState = adcReadyStateComplete Then Exit Do
        DoEvents
        n = n + 1
        If (Timer - t) * 1000 > ms Or Timer < t Then Exit Do
    Loop
    WaitDone = dc.ReadyState
    Pump 500
End Function

' DoEvents for ms
Private Sub Pump(ByVal ms As Long)
    Dim t As Single
    t = Timer
    Do While (Timer - t) * 1000 < ms And Timer >= t
        DoEvents
    Loop
End Sub

Private Function Cols() As Variant
    Cols = Array(Array("ID", CInt(adInteger), CLng(-1), False), Array("Name", CInt(adVarChar), CLng(20), True))
End Function

Private Sub MakeDb()
    Dim cat As Object, c As New ADODB.Connection, p As String
    On Error Resume Next
    p = DBDIR & "\r51.mdb"
    If Len(Dir$(p)) > 0 Then Kill p
    If Len(Dir$(DBDIR & "\rds51err.log")) > 0 Then Kill DBDIR & "\rds51err.log"
    Set cat = New ADOX.Catalog
    cat.Create CN
    Set cat = Nothing
    c.Open CN
    c.Execute "CREATE TABLE T51 (ID INTEGER CONSTRAINT PK PRIMARY KEY, Name VARCHAR(30), Price CURRENCY)"
    c.Execute "INSERT INTO T51 VALUES (1, 'one', 1.5)"
    c.Execute "INSERT INTO T51 VALUES (2, 'two', 2.5)"
    c.Execute "INSERT INTO T51 VALUES (3, 'three', 3.5)"
    c.Execute "INSERT INTO T51 VALUES (4, 'four', 4.5)"
    c.Close
    E "makedb"
End Sub

' the other scheme on the same port: https://host:80, http://host:443
Private Function Swap(ByVal url As String) As String
    If LCase$(Left$(url, 8)) = "https://" Then Swap = "http://" & Mid$(url, 9) Else Swap = "https://" & Mid$(url, 8)
End Function

' ---- 1: https:// - the data factory and a DataControl over TLS; the wrong scheme for a port
Private Sub T1()
    Dim ds As New RDS.DataSpace, o As Object, x As Object, rs As Object, ev As New CDc
    On Error Resume Next
    Out "T1 https"
    Set o = ds.CreateObject("RDSServer.DataFactory", SSL)
    E "create"
    Out "  proxy=" & TypeName(o)
    Set rs = o.Query(CN, "SELECT ID, Name, Price FROM T51 ORDER BY ID")
    E "query"
    Shape rs, "query"
    Rows rs, "query rows"
    rs.MoveFirst
    rs!Name = "uno"
    rs.Update
    E "edit"
    o.SubmitChanges CN, rs
    E "submit"
    Set rs = o.Query(CN, "SELECT ID, Name FROM T51 WHERE ID = 1")
    E "requery"
    Rows rs, "after submit"
    Set rs = o.Query(CN, "SELECT FROM nowhere")
    E "query bad"
    Set rs = o.CreateRecordSet(Cols())
    E "remote create"
    Shape rs, "remote create"
    Set ev.dc = New RDS.DataControl
    Out "  exec=" & ev.dc.ExecuteOptions & " fetch=" & ev.dc.FetchOptions
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.Server = SSL
    ev.dc.Connect = CN
    ev.dc.SQL = "SELECT ID, Name FROM T51 ORDER BY ID"
    ev.dc.Refresh
    E "dc refresh"
    Out "  trace:" & ev.Take
    Rows ev.dc.Recordset, "dc rows"
    ev.dc.Recordset.MoveLast
    ev.dc.Recordset!Name = "vier"
    ev.dc.Recordset.Update
    ev.dc.SubmitChanges
    E "dc submit"
    ev.dc.Refresh
    E "dc refresh2"
    Rows ev.dc.Recordset, "dc rows2"
    Out "  trace:" & ev.Take
    Set x = ds.CreateObject("RDSServer.DataFactory", Swap(SRV))
    E "create https on http"
    Set rs = x.Query(CN, "SELECT ID FROM T51")
    E "query https on http"
    Set x = ds.CreateObject("RDSServer.DataFactory", Left$(SSL, InStrRev(SSL, ":")) & "1")
    Set rs = x.Query(CN, "SELECT ID FROM T51")
    E "query https port 1"
    Set x = ds.CreateObject("RDSServer.DataFactory", BADNAME)
    Set rs = x.Query(CN, "SELECT ID FROM T51")
    E "query wrong name"
    ev.dc.Server = BADNAME
    ev.dc.Refresh
    E "dc wrong name"
    Out "  trace:" & ev.Take
    ev.dc.Server = Swap(SRV)
    ev.dc.Refresh
    E "dc https on http"
    Out "  trace:" & ev.Take
    Set ev.dc = Nothing
End Sub

' a certificate the client does not trust
Private Sub TU()
    Dim ds As New RDS.DataSpace, o As Object, rs As Object, ev As New CDc
    On Error Resume Next
    Out "TU untrusted"
    Set o = ds.CreateObject("RDSServer.DataFactory", SSL)
    Set rs = o.Query(CN, "SELECT ID FROM T51")
    E "query"
    Set ev.dc = New RDS.DataControl
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.Server = SSL
    ev.dc.Connect = CN
    ev.dc.SQL = "SELECT ID FROM T51"
    ev.dc.Refresh
    E "dc refresh"
    Out "  trace:" & ev.Take
    Set ev.dc = Nothing
End Sub

' one Refresh through a handler: its rows, or its error and events
Private Sub H(ev As CDc, ByVal hnd As String, ByVal cnx As String, ByVal sql As String, ByVal lbl As String)
    On Error Resume Next
    ev.dc.Handler = hnd
    ev.dc.Connect = cnx
    ev.dc.SQL = sql
    ev.dc.Refresh
    If Err.Number <> 0 Then
        E lbl
    Else
        Rows ev.dc.Recordset, lbl
    End If
    Out "   trace:" & ev.Take
End Sub

' a change of the first row through a handler (its access right): SubmitChanges, then the row as the server has it
Private Sub HW(ev As CDc, ByVal cnx As String, ByVal nm As String, ByVal lbl As String)
    On Error Resume Next
    ev.dc.Handler = "MSDFMAP.Handler,rds51.ini"
    ev.dc.Connect = cnx
    ev.dc.SQL = "ById(1)"
    ev.dc.Refresh
    E lbl & " refresh"
    ev.dc.Recordset!Name = nm
    ev.dc.Recordset.Update
    E lbl & " edit"
    ev.dc.SubmitChanges
    E lbl & " submit"
    ev.dc.Connect = "Data Source=R51"
    ev.dc.Refresh
    E lbl & " refresh2"
    Rows ev.dc.Recordset, lbl
    Out "   trace:" & ev.Take
End Sub

' ---- 2: the handler of the server: MSDFMAP.Handler and the customization file (rds51.ini, rds51b.ini)
Private Sub T2()
    Dim ev As New CDc, f As Integer, s As String, H1 As String
    On Error Resume Next
    Out "T2 handler"
    Set ev.dc = New RDS.DataControl
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.Server = SRV
    H1 = "MSDFMAP.Handler,rds51.ini"
    H ev, H1, "Data Source=R51", "ById(2)", "h1 ById(2)"
    H ev, H1, "Data Source=R51", "Between(1,3)", "h2 Between(1,3)"
    H ev, H1, "Data Source=R51", "NameIs('two')", "h3 NameIs('two')"
    H ev, H1, "Data Source=R51", "All", "h4 All"
    H ev, H1, "Data Source=R51", "byid(3)", "h5 byid(3)"
    H ev, H1, "Data Source=R51", "ById( 2 )", "h6 ById( 2 )"
    H ev, H1, "Data Source=R51", "ById(2,3)", "h7 ById(2,3)"
    H ev, H1, "Data Source=R51", "ById()", "h8 ById()"
    H ev, H1, "Data Source=R51", "Unknown(1)", "h9 Unknown(1)"
    H ev, H1, "Data Source=R51", "SELECT ID FROM T51", "h10 plain SQL"
    H ev, H1, "Data Source=R51", "Blank(1)", "h11 Blank(1)"
    H ev, H1, "Data Source=R51", "NoSql(1)", "h12 NoSql(1)"
    H ev, H1, "Data Source=R51", "ById(2) ", "h13 ById(2)+space"
    H ev, H1, "Data Source=R51", "ById", "h14 ById"
    H ev, H1, "data source=r51", "All", "h15 data source=r51"
    H ev, H1, "Data Source=R51;Extra=1", "All", "h16 R51;Extra=1"
    H ev, H1, "Provider=Foo;Data Source=R51", "All", "h17 Provider=Foo;R51"
    H ev, H1, "Data Source = R51", "All", "h18 Data Source = R51"
    H ev, H1, "R51", "All", "h19 R51"
    H ev, H1, "Data Source=Nope", "All", "h20 Nope"
    H ev, H1, "Data Source=R51NO", "All", "h21 R51NO"
    H ev, H1, "Data Source=R51NA", "All", "h22 R51NA"
    H ev, H1, "Data Source=R51EMPTY", "All", "h23 R51EMPTY"
    H ev, H1, "Data Source=R51RO", "All", "h24 R51RO"
    H ev, H1, "Data Source=R51U", "All", "h25 R51U"
    H ev, H1, "Data Source=R51V", "All", "h26 R51V"
    H ev, H1, CN, "SELECT ID FROM T51", "h27 the client's own"
    H ev, "MSDFMAP.Handler", "Data Source=R51", "All", "h30 msdfmap.ini"
    H ev, "MSDFMAP.Handler,nope.ini", "Data Source=R51", "All", "h31 nope.ini"
    H ev, "Nope.Handler", "Data Source=R51", "All", "h32 Nope.Handler"
    H ev, "msdfmap.handler,RDS51.INI", "Data Source=R51", "ById(4)", "h33 lower case"
    H ev, "MSDFMAP.Handler,rds51b.ini", CN, "SELECT ID, Name FROM T51 WHERE ID < 3 ORDER BY ID", "h34 rds51b own"
    H ev, "MSDFMAP.Handler,rds51b.ini", "Data Source=Short", "Two", "h35 rds51b Two"
    H ev, "MSDFMAP.Handler,rds51b.ini", "Data Source=Short", "Two()", "h36 rds51b Two()"
    H ev, "MSDFMAP.Handler,rds51b.ini", "Data Source=Short", "SELECT ID FROM T51 WHERE ID = 3", "h37 rds51b Short own SQL"
    H ev, "", "Data Source=R51", "All", "h38 no handler"
    HW ev, "Data Source=R51", "eins", "w1 R51"
    HW ev, "Data Source=R51RO", "zwei", "w2 R51RO"
    HW ev, "Data Source=R51U", "drei", "w3 R51U"
    Set ev.dc = Nothing
    f = FreeFile
    Open DBDIR & "\rds51err.log" For Input As #f
    If Err.Number <> 0 Then
        Out "  log: none"
        Err.Clear
    Else
        Do While Not EOF(f)
            Line Input #f, s
            If InStr(s, "datetime=") > 0 Then s = Left$(s, InStr(s, "datetime=") + 8) & "<time>"
            Out "  log: " & s
        Loop
        Close #f
    End If
End Sub

' an asynchronous Refresh: ReadyState when it returns, the events until it is complete, the rows
Private Sub AR(ev As CDc, ByVal srvr As String, ByVal sql As String, ByVal fetch As Long, ByVal lbl As String)
    Dim st As Long
    On Error Resume Next
    ev.dc.Server = srvr
    ev.dc.Connect = CN
    ev.dc.SQL = sql
    ev.dc.ExecuteOptions = adcExecAsync
    ev.dc.FetchOptions = fetch
    Out "  " & lbl & ": before=" & ev.dc.ReadyState & " trace:" & ev.Take
    ev.dc.Refresh
    E lbl & " refresh"
    Out "  " & lbl & ": returned ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    st = WaitDone(ev.dc, 10000)
    E lbl & " wait"
    Out "  " & lbl & ": done ready=" & st & " trace:" & ev.Take
    Rows ev.dc.Recordset, lbl & " rows"
End Sub

' ---- 3: ExecuteOptions = adcExecAsync - Refresh and SubmitChanges return at once; ReadyState and the events
Private Sub T3()
    Dim ev As New CDc, st As Long, rs As Object, o As Object, ds As New RDS.DataSpace
    On Error Resume Next
    Out "T3 async"
    Set ev.dc = New RDS.DataControl
    ev.Peek = True
    AR ev, SRV, "SELECT ID, Name FROM T51 ORDER BY ID", adcFetchUpFront, "a1 upfront"
    AR ev, SRV, "SELECT ID, Name FROM T51 WHERE ID > 2 ORDER BY ID", adcFetchBackground, "a2 background"
    AR ev, SRV, "SELECT ID, Name FROM T51 WHERE ID < 3 ORDER BY ID", adcFetchAsync, "a3 fetchasync"
    AR ev, SSL, "SELECT ID FROM T51 WHERE ID = 4", adcFetchUpFront, "a4 https"
    AR ev, SRV, "SELECT nothing FROM nowhere", adcFetchUpFront, "a5 bad sql"
    AR ev, Left$(SRV, InStrRev(SRV, ":")) & "1", "SELECT ID FROM T51", adcFetchUpFront, "a6 port 1"
    AR ev, "", "SELECT ID FROM T51 WHERE ID = 2", adcFetchUpFront, "a7 no server"
    ' Cancel right after Refresh
    ev.dc.Server = SRV
    ev.dc.SQL = "SELECT ID, Name FROM T51 ORDER BY ID"
    ev.dc.ExecuteOptions = adcExecAsync
    ev.dc.FetchOptions = adcFetchUpFront
    ev.dc.Refresh
    E "c1 refresh"
    Out "  c1: returned ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    ev.dc.Cancel
    E "c1 cancel"
    Out "  c1: cancelled ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    Pump 1500
    Out "  c1: later ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    Rows ev.dc.Recordset, "c1 rows"
    ' Cancel when nothing goes on
    ev.dc.Cancel
    E "c2 cancel idle"
    Out "  c2: ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    ' two Refreshes one after the other
    ev.dc.SQL = "SELECT ID FROM T51 WHERE ID = 1"
    ev.dc.Refresh
    E "d1 refresh"
    ev.dc.SQL = "SELECT ID FROM T51 WHERE ID = 3"
    ev.dc.Refresh
    E "d1 refresh again"
    Out "  d1: returned ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    st = WaitDone(ev.dc, 10000)
    Pump 500
    Out "  d1: done ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    Rows ev.dc.Recordset, "d1 rows"
    ' a property set while a Refresh goes on
    ev.dc.SQL = "SELECT ID FROM T51 WHERE ID = 2"
    ev.dc.Refresh
    E "p1 refresh"
    ev.dc.Connect = CN
    E "p1 connect"
    Out "  p1: sql=" & ev.dc.SQL & " ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    st = WaitDone(ev.dc, 10000)
    Out "  p1: done ready=" & st & " trace:" & ev.Take
    ' the recordset while it is loading: its members
    ev.dc.SQL = "SELECT ID, Name FROM T51 ORDER BY ID"
    ev.dc.Refresh
    Set rs = ev.dc.Recordset
    E "e1 recordset"
    Out "  e1: " & V(rs)
    Out "  e1: count=" & rs.RecordCount
    E "e1 count"
    st = WaitDone(ev.dc, 10000)
    Out "  e1: done ready=" & st & " trace:" & ev.Take
    ' an asynchronous SubmitChanges
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.Refresh
    E "s1 refresh"
    ev.Take
    ev.dc.ExecuteOptions = adcExecAsync
    ev.dc.Recordset.MoveFirst
    ev.dc.Recordset!Name = "async"
    ev.dc.Recordset.Update
    ev.dc.SubmitChanges
    E "s1 submit"
    Out "  s1: returned ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    st = WaitDone(ev.dc, 10000)
    Pump 500
    Out "  s1: done ready=" & st & " trace:" & ev.Take
    Set o = ds.CreateObject("RDSServer.DataFactory", SRV)
    Set rs = o.Query(CN, "SELECT ID, Name FROM T51 WHERE ID = 1")
    Rows rs, "s1 server"
    ' SubmitChanges that fails asynchronously (a key that is there already)
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.Refresh
    ev.Take
    ev.dc.ExecuteOptions = adcExecAsync
    ev.dc.Recordset.AddNew
    ev.dc.Recordset!ID = 2
    ev.dc.Recordset!Name = "dup"
    ev.dc.Recordset.Update
    ev.dc.SubmitChanges
    E "s2 submit"
    Out "  s2: returned ready=" & ev.dc.ReadyState & " trace:" & ev.Take
    st = WaitDone(ev.dc, 10000)
    Pump 500
    Out "  s2: done ready=" & st & " trace:" & ev.Take
    ev.dc.CancelUpdate
    E "s2 cancelupdate"
    Set ev.dc = Nothing
End Sub

' ---- 4: business objects - a class of an ActiveX DLL on the server (LbRds51Biz.Orders), its methods over HTTP
Private Sub T4()
    Dim ds As New RDS.DataSpace, o As Object, x As Object, rs As Object, n As Long, a As Variant
    On Error Resume Next
    Out "T4 business objects"
    Set o = ds.CreateObject("LbRds51Biz.Orders", SRV)
    E "create"
    Out "  proxy=" & TypeName(o)
    Out "  echo=" & V(o.Echo("a")) & " " & V(o.Echo("b"))
    E "echo"
    Out "  sum=" & V(o.Sum(2, 3.25))
    E "sum"
    Out "  kinds=" & o.Kinds(5) & " " & o.Kinds(70000) & " " & o.Kinds("s") & " " & o.Kinds(Null) & " " & o.Kinds(CCur(2)) & _
        " " & o.Kinds(#1/2/2026#) & " " & o.Kinds(True) & " " & o.Kinds(2.5) & " " & o.Kinds(CSng(1.5)) & " " & o.Kinds(CByte(7))
    E "kinds"
    Out "  kinds array=" & o.Kinds(Array(1, 2))
    E "kinds array"
    Out "  kinds empty=" & o.Kinds(Empty)
    E "kinds empty"
    Out "  kinds decimal=" & o.Kinds(CDec(1.25))
    E "kinds decimal"
    Out "  kinds object=" & o.Kinds(o)
    E "kinds object"
    Set rs = o.GetList(CN, "SELECT ID, Name, Price FROM T51 ORDER BY ID")
    E "getlist"
    Shape rs, "getlist"
    Rows rs, "getlist rows"
    Out "  countrows=" & V(o.CountRows(rs))
    E "countrows"
    rs.MoveFirst
    rs!Name = "biz"
    rs.Update
    rs.AddNew
    rs!ID = 9
    rs!Name = "nine"
    rs!Price = 9
    rs.Update
    Out "  saverows=" & V(o.SaveRows(CN, rs))
    E "saverows"
    Set rs = o.GetList(CN, "SELECT ID, Name FROM T51 ORDER BY ID")
    Rows rs, "after saverows"
    n = 5
    o.Twice n
    E "twice"
    Out "  twice=" & n
    n = 5
    Out "  addto=" & V(o.AddTo(n, 3)) & " n=" & n
    E "addto"
    Out "  fail=" & V(o.Fail(7))
    E "fail"
    a = o.Arr()
    E "arr"
    Out "  arr=" & V(a)
    Out "  nada=" & V(o.Nada())
    E "nada"
    Out "  nextday=" & V(o.NextDay(#2/3/2026#))
    E "nextday"
    Set x = o.NoRs()
    E "nors"
    Out "  nors=" & V(x)
    Out "  title=" & V(o.Title)
    E "title"
    Out "  nope=" & V(o.Nope(1))
    E "nope"
    Set o = ds.CreateObject("LbRds51Biz.Orders", SSL)
    Out "  https echo=" & V(o.Echo("s"))
    E "https echo"
    Set o = ds.CreateObject("LbRds51Biz.NotThere", SRV)
    E "create notthere"
    Out "  notthere=" & V(o.Echo("x"))
    E "notthere"
    Set o = ds.CreateObject("Scripting.FileSystemObject", SRV)
    Out "  fso=" & V(o.GetTempName())
    E "fso"
    Set o = ds.CreateObject("LbRds51Biz.Orders", "")
    E "create local"
    Out "  local=" & TypeName(o) & " " & V(o.Echo("l")) & " " & V(o.Echo("m"))
    E "local"
End Sub

' ---- 5: the safe mode of the server (HandlerRequired 1, DefaultHandler MSDFMAP.Handler, the stock msdfmap.ini)
Private Sub T5()
    Dim ds As New RDS.DataSpace, o As Object, rs As Object, ev As New CDc
    On Error Resume Next
    Out "T5 safe"
    Set o = ds.CreateObject("RDSServer.DataFactory", SRV)
    Set rs = o.Query(CN, "SELECT ID FROM T51 WHERE ID = 1")
    E "df query"
    Rows rs, "df query"
    Set rs = o.CreateRecordSet(Cols())
    E "df create"
    Shape rs, "df create"
    Set ev.dc = New RDS.DataControl
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.Server = SRV
    H ev, "", CN, "SELECT ID FROM T51 WHERE ID = 2", "s1 no handler"
    H ev, "", "Data Source=R51", "All", "s2 no handler R51"
    H ev, "MSDFMAP.Handler,rds51.ini", "Data Source=R51", "ById(3)", "s3 rds51.ini"
    H ev, "MSDFMAP.Handler,rds51b.ini", CN, "SELECT ID FROM T51 WHERE ID = 4", "s4 rds51b.ini"
    H ev, "Nope.Handler", "Data Source=R51", "All", "s5 Nope.Handler"
    H ev, "MSDFMAP.Handler", CN, "SELECT ID FROM T51", "s6 msdfmap.ini"
    Set ev.dc = Nothing
    Set o = ds.CreateObject("LbRds51Biz.Orders", SRV)
    Out "  biz echo=" & V(o.Echo("safe"))
    E "biz"
End Sub

Sub Main()
    Dim md As String, nm As String
    On Error Resume Next
    md = LCase$(Command$)
    If md = "" Then md = LCase$(Environ$("RDS51_MODE"))
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    SRV = Environ$("RDS51_SERVER")
    If SRV = "" Then SRV = "http://localhost:80"
    SSL = Environ$("RDS51_HTTPS")
    If SSL = "" Then SSL = "https://localhost:443"
    BADNAME = Environ$("RDS51_BADNAME")
    If BADNAME = "" Then BADNAME = "https://127.0.0.2:443"
    DBDIR = Environ$("RDS51_DBDIR")
    If DBDIR = "" Then DBDIR = App.Path
    CN = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & DBDIR & "\r51.mdb"
    nm = "d_rds51"
    If md = "safe" Then nm = "d_rds51s"
    If md = "untrusted" Then nm = "d_rds51u"
    If md = "biz" Then nm = "d_rds51b"
    If md = "handler" Then nm = "d_rds51h"
    gF = FreeFile
    Open App.Path & "\expected\" & nm & ".txt" For Output As #gF
    If md = "untrusted" Then
        TU
    ElseIf md = "handler" Then
        MakeDb
        T2
    ElseIf md = "biz" Then
        MakeDb
        T4
    ElseIf md = "safe" Then
        If Environ$("RDS51_NOMAKE") = "" Then MakeDb
        T5
    Else
        If Environ$("RDS51_NOMAKE") = "" Then MakeDb
        If md <> "makedb" Then
            T1
            T2
            T3
            T4
        End If
    End If
    Out "end"
    Close #gF
End Sub
