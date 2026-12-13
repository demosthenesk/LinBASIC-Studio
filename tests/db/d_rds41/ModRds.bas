Attribute VB_Name = "ModRds"
Option Explicit
' Phase 41 test d_rds41: Remote Data Services - RDS.DataControl, RDS.DataSpace and RDSServer.DataFactory,
' in the process (a recordset the program made, DataSpace.CreateObject with no server) and over HTTP
' (the server of RDS: IIS with msadcs.dll on Windows; LinBASIC's own server here: RDS41_SERVER).
' VB6 with RDS 6.0 (MDAC 2.8), ADO 2.8 and ADOX on Windows 7 with IIS 7.5.
Public gF As Integer
Private CN As String
Private SRV As String

Public Sub Out(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then Out "  err " & lbl & ": " & Err.Number & " [" & Replace(Err.Description, App.Path, "<path>") & "]"
    Err.Clear
End Sub

Private Function V(x As Variant) As String
    If IsObject(x) Then
        If x Is Nothing Then V = "Nothing" Else V = "O" & TypeName(x)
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
    Out "  " & lbl & ": " & TypeName(rs) & " state=" & rs.State & " loc=" & rs.CursorLocation & " cur=" & rs.CursorType & _
        " lock=" & rs.LockType & " fields=" & rs.Fields.Count
    For Each f In rs.Fields
        s = s & " " & f.Name & ":" & f.Type & "/" & f.DefinedSize & "/" & Hex$(f.Attributes)
    Next
    Out "   " & s
    E lbl
End Sub

Private Sub Wait(dc As RDS.DataControl)
    Dim i As Long, t As Single
    For i = 1 To 400
        If dc.ReadyState = adcReadyStateComplete Then Exit For
        t = Timer
        Do While Timer - t < 0.05 And Timer >= t
            DoEvents
        Loop
    Next
End Sub

Private Function Cols() As Variant
    Cols = Array(Array("ID", CInt(adInteger), CLng(-1), False), Array("Name", CInt(adVarChar), CLng(20), True), _
                 Array("Price", CInt(adCurrency), CLng(-1), True), Array("D", CInt(adDBDate), CLng(-1), True))
End Function

Private Sub Fill(rs As Object)
    Dim i As Long, nm
    On Error Resume Next
    nm = Array("pear", "apple", "fig", "kiwi")
    For i = 0 To 3
        rs.AddNew
        rs!ID = i + 1
        rs!Name = nm(i)
        rs!Price = (i + 1) * 7.5
        rs!D = DateSerial(2026, 1, i + 1)
        rs.Update
    Next
    E "fill"
End Sub

Private Sub MakeDb()
    Dim cat As Object, c As New ADODB.Connection, p As String
    On Error Resume Next
    p = App.Path & "\r41.mdb"
    If Len(Dir$(p)) > 0 Then Kill p
    Set cat = New ADOX.Catalog
    cat.Create CN
    Set cat = Nothing
    c.Open CN
    c.Execute "CREATE TABLE T41 (ID INTEGER CONSTRAINT PK PRIMARY KEY, Name VARCHAR(30), Price CURRENCY, D DATETIME)"
    c.Execute "INSERT INTO T41 VALUES (1, 'one', 1.5, #2026-02-01#)"
    c.Execute "INSERT INTO T41 VALUES (2, 'two', 2.5, #2026-02-02#)"
    c.Execute "INSERT INTO T41 VALUES (3, 'three', 3.5, #2026-02-03#)"
    c.Close
    E "makedb"
End Sub

' ---- 1: a DataControl and its properties without data
Private Sub T1()
    Dim dc As New RDS.DataControl, x As Object
    On Error Resume Next
    Out "T1 defaults"
    Out "  type=" & TypeName(dc) & " sql=" & V(dc.SQL) & " server=" & V(dc.Server) & " connect=" & V(dc.Connect)
    E "a"
    Out "  exec=" & dc.ExecuteOptions & " fetch=" & dc.FetchOptions & " ready=" & dc.ReadyState & " timeout=" & dc.InternetTimeout
    E "b"
    Out "  handler=" & V(dc.Handler) & " url=" & V(dc.URL) & " sort=" & V(dc.SortColumn) & "/" & dc.SortDirection
    E "c"
    Out "  filter=" & V(dc.FilterColumn) & " " & V(dc.FilterCriterion) & " " & V(dc.FilterValue)
    E "d"
    Set x = dc.Recordset
    E "recordset"
    Out "  recordset=" & V(x)
    dc.ExecuteOptions = 3
    E "exec 3"
    dc.ExecuteOptions = adcExecAsync
    E "exec 2"
    Out "  exec=" & dc.ExecuteOptions
    dc.FetchOptions = 0
    E "fetch 0"
    dc.FetchOptions = adcFetchAsync
    E "fetch 3"
    Out "  fetch=" & dc.FetchOptions
    dc.InternetTimeout = 5000
    Out "  timeout=" & dc.InternetTimeout
    dc.Refresh
    E "refresh"
    dc.SubmitChanges
    E "submit"
    dc.CancelUpdate
    E "cancel"
    dc.Reset
    E "reset"
    dc.FilterCriterion = "~"
    E "criterion ~"
    Out "  criterion=" & V(dc.FilterCriterion)
End Sub

' ---- 2: DataFactory and DataControl make recordsets in the process
Private Sub T2()
    Dim df As New RDSServer.DataFactory, dc As New RDS.DataControl, rs As Object, ds As New RDS.DataSpace, o As Object
    On Error Resume Next
    Out "T2 CreateRecordSet"
    Set rs = df.CreateRecordSet(Cols())
    E "df"
    Shape rs, "df"
    Fill rs
    Rows rs, "df rows"
    Set rs = dc.CreateRecordSet(Cols())
    E "dc"
    Shape rs, "dc"
    Set rs = df.CreateRecordSet(Array(Array("A", CInt(adInteger), CLng(-1), True), Array("B", CInt(adVarWChar), CLng(5), False)))
    E "df2"
    Shape rs, "df2"
    Set rs = df.CreateRecordSet(Array("A", 3, -1, True))
    E "bad1"
    Set rs = df.CreateRecordSet(Array(Array("A", 999, -1, True)))
    E "bad2"
    Set rs = df.CreateRecordSet(5)
    E "bad3"
    Out "  timeout=" & ds.InternetTimeout
    Set o = ds.CreateObject("RDSServer.DataFactory", "")
    E "ds local"
    Out "  local=" & TypeName(o)
    Set rs = o.Query(CN, "SELECT ID, Name, Price, D FROM T41 ORDER BY ID")
    E "query"
    Shape rs, "query"
    Rows rs, "query rows"
    Set rs = o.Query(CN, "SELECT FROM nowhere")
    E "query bad"
    Set o = ds.CreateObject("Nope.Nothing", "")
    E "ds bad progid"
    Out "  bad=" & V(o)
End Sub

' ---- 3: a DataControl over a recordset the program gives it (SourceRecordset)
Private Sub T3()
    Dim df As New RDSServer.DataFactory, ev As New CDc, rs As Object, x As Object
    On Error Resume Next
    Out "T3 SourceRecordset"
    Set ev.dc = New RDS.DataControl
    Set rs = df.CreateRecordSet(Cols())
    Fill rs
    Set ev.dc.SourceRecordset = rs
    E "source"
    Out "  ready=" & ev.dc.ReadyState
    Set x = ev.dc.Recordset
    E "recordset"
    Out "  same=" & (x Is rs) & " count=" & x.RecordCount
    ev.dc.SortColumn = "Name"
    ev.dc.Reset
    E "sort"
    Rows ev.dc.Recordset, "sort Name"
    ev.dc.SortDirection = False
    ev.dc.Reset
    E "sort desc"
    Rows ev.dc.Recordset, "sort Name desc"
    ev.dc.SortColumn = ""
    ev.dc.FilterColumn = "Price"
    ev.dc.FilterCriterion = ">"
    ev.dc.FilterValue = "10"
    ev.dc.Reset
    E "filter"
    Rows ev.dc.Recordset, "filter Price>10"
    ev.dc.FilterCriterion = "="
    ev.dc.FilterValue = "22.5"
    ev.dc.Reset False
    E "filter2"
    Rows ev.dc.Recordset, "filter Price=22.5 (Reset False)"
    ev.dc.FilterColumn = ""
    ev.dc.Reset
    E "unfilter"
    Rows ev.dc.Recordset, "no filter"
    ev.dc.Recordset.MoveFirst
    ev.dc.Recordset!Name = "changed"
    ev.dc.Recordset.Update
    E "edit"
    ev.dc.CancelUpdate
    E "cancelupdate"
    ev.dc.Recordset.MoveFirst
    E "move"
    Out "  after cancel: " & V(ev.dc.Recordset.Fields("Name").Value)
    E "after cancel"
    Out "  status=" & ev.dc.Recordset.Status
    E "status"
    ev.dc.SubmitChanges
    E "submit"
    ev.dc.Refresh
    E "refresh"
    Set ev.dc.SourceRecordset = Nothing
    E "source nothing"
    ev.dc.SourceRecordset = rs
    E "source let"
    Out "  events state=" & ev.NState & " err=" & ev.NErr
    Set ev.dc = Nothing
End Sub

' ---- 4: over HTTP: DataSpace.CreateObject with a server, a DataControl with Server/Connect/SQL
Private Sub T4()
    Dim ds As New RDS.DataSpace, o As Object, rs As Object, ev As New CDc, x As Object
    On Error Resume Next
    Out "T4 server"
    Set o = ds.CreateObject("RDSServer.DataFactory", SRV)
    E "create"
    Out "  proxy=" & TypeName(o)
    Set rs = o.Query(CN, "SELECT ID, Name, Price, D FROM T41 ORDER BY ID")
    E "query"
    Shape rs, "query"
    Rows rs, "query rows"
    rs.MoveFirst
    rs!Name = "uno"
    rs.Update
    rs.AddNew
    rs!ID = 4
    rs!Name = "four"
    rs!Price = 4.5
    rs!D = DateSerial(2026, 2, 4)
    rs.Update
    E "edit"
    o.SubmitChanges CN, rs
    E "submit"
    Set rs = o.Query(CN, "SELECT ID, Name FROM T41 ORDER BY ID")
    E "requery"
    Rows rs, "after submit"
    Set rs = o.Query(CN, "SELECT FROM nowhere")
    E "query bad"
    Set rs = o.CreateRecordSet(Cols())
    E "remote create"
    Shape rs, "remote create"
    Set x = ds.CreateObject("RDSServer.DataFactory", "http://localhost:1")
    E "create port 1"
    Set rs = x.Query(CN, "SELECT ID FROM T41")
    E "query port 1"

    Set ev.dc = New RDS.DataControl
    ev.dc.Server = SRV
    ev.dc.Connect = CN
    ev.dc.SQL = "SELECT ID, Name, Price FROM T41 ORDER BY ID"
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.FetchOptions = adcFetchUpFront
    Out "  ready before=" & ev.dc.ReadyState
    ev.dc.Refresh
    E "dc refresh"
    Out "  ready=" & ev.dc.ReadyState
    Shape ev.dc.Recordset, "dc"
    Rows ev.dc.Recordset, "dc rows"
    ev.dc.Recordset.MoveLast
    ev.dc.Recordset!Price = 44
    ev.dc.Recordset.Update
    ev.dc.SubmitChanges
    E "dc submit"
    ev.dc.Recordset.MoveFirst
    ev.dc.Recordset!Name = "not kept"
    ev.dc.Recordset.Update
    ev.dc.CancelUpdate
    E "dc cancel"
    ev.dc.Recordset.MoveFirst
    E "dc move"
    Out "  after cancel: " & V(ev.dc.Recordset.Fields("Name").Value)
    E "dc after cancel"
    ev.dc.Refresh
    E "dc refresh2"
    Rows ev.dc.Recordset, "dc rows2"
    ev.dc.SQL = "SELECT nothing FROM nowhere"
    ev.dc.Refresh
    E "dc bad sql"
    Out "  ready bad=" & ev.dc.ReadyState
    Out "  events state=" & ev.NState & " err=" & ev.NErr

    ev.Quiet = True
    ev.NState = 0
    ev.NErr = 0
    ev.dc.SQL = "SELECT ID FROM T41 ORDER BY ID"
    ev.dc.ExecuteOptions = adcExecAsync
    ev.dc.FetchOptions = adcFetchAsync
    ev.dc.Refresh
    E "async refresh"
    Wait ev.dc
    Out "  async ready=" & ev.dc.ReadyState & " events>0=" & (ev.NState > 0) & " err=" & ev.NErr
    Rows ev.dc.Recordset, "async rows"
    ev.Quiet = False
    ev.dc.ExecuteOptions = adcExecSync
    ev.dc.FetchOptions = adcFetchUpFront
    ev.dc.Server = "http://localhost:1"
    ev.dc.SQL = "SELECT ID FROM T41"
    ev.dc.Refresh
    E "dc port 1"
    Set ev.dc = Nothing
End Sub

Sub Main()
    On Error Resume Next
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    gF = FreeFile
    Open App.Path & "\expected\d_rds41.txt" For Output As #gF
    CN = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "\r41.mdb"
    SRV = Environ$("RDS41_SERVER")
    If SRV = "" Then SRV = "http://localhost"
    MakeDb
    T1
    T2
    T3
    If Command$ <> "local" Then T4
    Out "end"
    Close #gF
End Sub
