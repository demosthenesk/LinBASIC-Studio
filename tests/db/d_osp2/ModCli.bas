Attribute VB_Name = "ModCli"
Option Explicit
Public Ctl As Object
Public CnStr As String
' Phase 66: ADO with the OLE DB Simple Provider of Microsoft (Provider=MSDAOSP;Data Source=Project.Class): the
' Recordset over the providers of an ActiveX DLL, and what the provider is asked, in order

Public Function LogPath() As String
    LogPath = App.Path & "\expected\d_osp2.txt"
End Function

Public Sub WriteLog(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open LogPath For Append As #f
    Print #f, s
    Close #f
End Sub

Public Function VS(v As Variant) As String
    If IsNull(v) Then
        VS = "Null"
    ElseIf IsEmpty(v) Then
        VS = "Empty"
    ElseIf IsObject(v) Then
        VS = "<" & TypeName(v) & ">"
    Else
        VS = TypeName(v) & ":" & CStr(v)
    End If
End Function

Public Sub Er(ByVal what As String)
    If Err.Number <> 0 Then
        WriteLog "  ! " & what & ": " & Err.Number & " [" & Err.Source & "] " & Err.Description
        Err.Clear
    End If
End Sub

Public Sub RsInfo(rs As ADODB.Recordset)
    Dim f As ADODB.Field, s As String
    On Error Resume Next
    WriteLog "  state=" & rs.State & " cursor=" & rs.CursorType & " lock=" & rs.LockType & " loc=" & rs.CursorLocation & " count=" & rs.RecordCount & " fields=" & rs.Fields.Count
    Er "info"
    For Each f In rs.Fields
        WriteLog "  field " & f.Name & " type=" & f.Type & " size=" & f.DefinedSize & " attr=" & Hex$(f.Attributes) & " prec=" & f.Precision & " scale=" & f.NumericScale
        Er "field"
    Next
    s = ""
    s = s & " addnew=" & rs.Supports(adAddNew) & " delete=" & rs.Supports(adDelete) & " update=" & rs.Supports(adUpdate)
    s = s & " bookmark=" & rs.Supports(adBookmark) & " find=" & rs.Supports(adFind) & " movep=" & rs.Supports(adMovePrevious)
    s = s & " approx=" & rs.Supports(adApproxPosition) & " resync=" & rs.Supports(adResync) & " index=" & rs.Supports(adIndex)
    s = s & " batch=" & rs.Supports(adUpdateBatch) & " holdrec=" & rs.Supports(adHoldRecords) & " notify=" & rs.Supports(adNotify)
    WriteLog "  supports" & s
    Er "supports"
End Sub

Public Sub RsRows(rs As ADODB.Recordset)
    Dim s As String, i As Long, n As Long
    On Error Resume Next
    If rs.State <> 1 Then WriteLog "  (closed)": Exit Sub
    rs.MoveFirst
    Er "movefirst"
    Do While Not rs.EOF
        s = "  row " & rs.AbsolutePosition & ":"
        For i = 0 To rs.Fields.Count - 1
            s = s & " " & VS(rs.Fields(i).Value)
        Next
        WriteLog s
        Er "row"
        rs.MoveNext
        Er "movenext"
        n = n + 1
        If n > 40 Or Err.Number <> 0 Then Exit Do
    Loop
End Sub


Public Function OpenRs(ByVal member As String, Optional ByVal loc As Long = adUseServer, Optional ByVal ct As Long = adOpenForwardOnly, Optional ByVal lt As Long = adLockReadOnly) As ADODB.Recordset
    Dim rs As New ADODB.Recordset
    On Error Resume Next
    rs.CursorLocation = loc
    rs.Open member, CnStr, ct, lt
    Er "open " & member
    Set OpenRs = rs
End Function

Sub Main()
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(LogPath) <> "" Then Kill LogPath
    WriteLog "start"
    Set Ctl = CreateObject("OspLib66.CCtl")
    CnStr = "Provider=MSDAOSP;Data Source=OspLib66.CSrc;OLE DB Services=-2"
    TestConn
    TestOpen
    TestOps adUseServer
    TestOps adUseClient
    TestEvents adUseServer
    TestEvents adUseClient
    TestAsync adUseServer
    TestAsync adUseClient
    TestErrors
    WriteLog "end"
End Sub

Private Sub TestConn()
    Dim cn As New ADODB.Connection, rs As ADODB.Recordset, i As Long
    On Error Resume Next
    WriteLog "== connection"
    cn.Open CnStr
    Er "cn.open"
    WriteLog "  state=" & cn.State & " provider=" & cn.Provider & " mode=" & cn.Mode & " loc=" & cn.CursorLocation
    Set rs = New ADODB.Recordset
    rs.Open "main", cn
    Er "rs.open main"
    WriteLog "  source=" & rs.Source & " active=" & (rs.ActiveConnection Is Nothing)
    RsInfo rs
    RsRows rs
    rs.Close
    Er "rs.close"
    WriteLog "  -- the same connection again: member main"
    rs.Open "main", cn, adOpenStatic, adLockOptimistic
    Er "rs.open static"
    RsInfo rs
    rs.Close
    WriteLog "  -- cn.Execute main"
    Set rs = cn.Execute("main")
    Er "execute"
    WriteLog "  state=" & rs.State & " count=" & rs.RecordCount
    rs.Close
    WriteLog "  -- command text, table"
    Set rs = New ADODB.Recordset
    rs.Open "main", cn, adOpenKeyset, adLockOptimistic, adCmdTable
    Er "cmdtable"
    WriteLog "  state=" & rs.State
    rs.Close
    Set rs = New ADODB.Recordset
    rs.Open "", cn
    Er "empty member"
    WriteLog "  state=" & rs.State
    rs.Close
    cn.Close
    Er "cn.close"
    WriteLog "  -- Data Source = the provider class itself"
    cn.Open "Provider=MSDAOSP;Data Source=OspLib66.COsp;OLE DB Services=-2"
    Er "cn.open osp"
    Set rs = New ADODB.Recordset
    rs.Open "main", cn
    Er "rs.open osp"
    WriteLog "  state=" & rs.State
    rs.Close
    cn.Close
    WriteLog "  -- Data Source = no such class"
    cn.Open "Provider=MSDAOSP;Data Source=OspLib66.NoSuch;OLE DB Services=-2"
    Er "cn.open nosuch"
    Set rs = New ADODB.Recordset
    rs.Open "main", cn
    Er "rs.open nosuch"
    cn.Close
    Er "close"
End Sub

Private Sub TestOpen()
    Dim rs As ADODB.Recordset
    On Error Resume Next
    WriteLog "== open with the connection string"
    Set rs = OpenRs("main")
    RsInfo rs
    RsRows rs
    WriteLog "  listeners=" & Ctl.Last.ListenerCount
    WriteLog "  close"
    rs.Close
    Er "close"
    WriteLog "  closed: listeners=" & Ctl.Last.ListenerCount
    Set rs = Nothing
    WriteLog "== open: member adors (an ADO Recordset)"
    Set rs = OpenRs("adors")
    WriteLog "  state=" & rs.State
    RsRows rs
    rs.Close
    WriteLog "== open: client cursor"
    Set rs = OpenRs("main", adUseClient, adOpenStatic, adLockOptimistic)
    RsInfo rs
    WriteLog "  listeners=" & Ctl.Last.ListenerCount
    rs.Close
    WriteLog "  closed: listeners=" & Ctl.Last.ListenerCount
    WriteLog "== open: keyset, optimistic"
    Set rs = OpenRs("main", adUseServer, adOpenKeyset, adLockOptimistic)
    RsInfo rs
    rs.Close
    WriteLog "== open: dynamic, pessimistic"
    Set rs = OpenRs("main", adUseServer, adOpenDynamic, adLockPessimistic)
    RsInfo rs
    rs.Close
    WriteLog "== open: batch optimistic"
    Set rs = OpenRs("main", adUseServer, adOpenStatic, adLockBatchOptimistic)
    RsInfo rs
    rs.Close
End Sub

Private Sub TestOps(ByVal loc As Long)
    Dim rs As ADODB.Recordset, b As Variant, o As Object
    On Error Resume Next
    WriteLog "== operations, cursor location " & loc
    Set rs = OpenRs("main", loc, adOpenKeyset, adLockOptimistic)
    Set o = Ctl.Last
    WriteLog "  osp=" & o.Dump
    WriteLog "-- edit Name of row 1"
    rs.MoveFirst
    rs!Name = "Anne"
    Er "let name"
    WriteLog "  editmode=" & rs.EditMode & " value=" & VS(rs!Name.Value) & " osp=" & VS(o.Cell(1, 2))
    rs.Update
    Er "update"
    WriteLog "  updated editmode=" & rs.EditMode & " osp=" & o.Dump
    WriteLog "-- edit the read-only ID"
    rs!ID = 9
    Er "let id"
    rs.Update
    Er "update id"
    rs.CancelUpdate
    Er "cancelupdate"
    WriteLog "  id=" & VS(rs!ID.Value) & " osp=" & o.Dump
    WriteLog "-- edit and move"
    rs.MoveNext
    rs!Born = #1/2/1986#
    Er "let born"
    rs.MoveNext
    Er "move after edit"
    WriteLog "  osp=" & o.Dump
    WriteLog "-- addnew"
    rs.AddNew
    Er "addnew"
    WriteLog "  editmode=" & rs.EditMode & " count=" & rs.RecordCount
    rs!Name = "Dora"
    rs!Born = #7/7/1977#
    Er "let new"
    rs.Update
    Er "update new"
    WriteLog "  added count=" & rs.RecordCount & " pos=" & rs.AbsolutePosition & " name=" & VS(rs!Name.Value) & " id=" & VS(rs!ID.Value)
    WriteLog "  osp=" & o.Dump
    WriteLog "-- addnew with values"
    rs.AddNew Array("Name", "Born"), Array("Eve", #8/8/1988#)
    Er "addnew array"
    WriteLog "  count=" & rs.RecordCount & " osp=" & o.Dump
    WriteLog "-- delete row 2"
    rs.MoveFirst
    rs.MoveNext
    rs.Delete
    Er "delete"
    WriteLog "  count=" & rs.RecordCount & " osp=" & o.Dump
    rs.MoveNext
    Er "movenext after delete"
    WriteLog "  pos=" & rs.AbsolutePosition & " name=" & VS(rs!Name.Value)
    RsRows rs
    WriteLog "-- find"
    rs.MoveFirst
    rs.Find "Name = 'Cleo'"
    Er "find"
    WriteLog "  eof=" & rs.EOF & " pos=" & rs.AbsolutePosition
    rs.Find "Name LIKE 'D*'"
    Er "find like"
    WriteLog "  eof=" & rs.EOF & " pos=" & rs.AbsolutePosition
    rs.MoveFirst
    rs.Find "ID > 2"
    Er "find id"
    WriteLog "  eof=" & rs.EOF & " pos=" & rs.AbsolutePosition
    WriteLog "-- bookmark"
    rs.MoveFirst
    rs.MoveNext
    b = rs.Bookmark
    Er "bookmark"
    rs.MoveLast
    rs.Bookmark = b
    Er "set bookmark"
    WriteLog "  back to " & VS(rs!Name.Value)
    WriteLog "-- sort"
    rs.Sort = "Name DESC"
    Er "sort"
    RsRows rs
    rs.Sort = ""
    Er "sort none"
    WriteLog "-- filter"
    rs.Filter = "Name > 'C'"
    Er "filter"
    WriteLog "  count=" & rs.RecordCount
    RsRows rs
    rs.Filter = adFilterNone
    Er "filter none"
    WriteLog "  count=" & rs.RecordCount
    WriteLog "-- requery"
    o.Quiet = True
    o.Poke 1, 2, "Anya"
    o.Quiet = False
    rs.Requery
    Er "requery"
    WriteLog "  count=" & rs.RecordCount
    RsRows rs
    WriteLog "-- resync"
    rs.MoveFirst
    rs.Resync adAffectCurrent
    Er "resync"
    WriteLog "-- save"
    If Dir(App.Path & "\osp.xml") <> "" Then Kill App.Path & "\osp.xml"
    rs.Save App.Path & "\osp.xml", adPersistXML
    Er "save"
    WriteLog "  saved " & (Dir(App.Path & "\osp.xml") <> "")
    WriteLog "-- clone"
    Dim r2 As ADODB.Recordset
    Set r2 = rs.Clone
    Er "clone"
    WriteLog "  clone count=" & r2.RecordCount
    r2.Close
    rs.Close
    Er "close"
End Sub

Private Sub TestEvents(ByVal loc As Long)
    Dim rs As ADODB.Recordset, o As Object
    On Error Resume Next
    WriteLog "== the provider's own changes, cursor location " & loc
    Set rs = OpenRs("main", loc, adOpenKeyset, adLockOptimistic)
    Set o = Ctl.Last
    rs.MoveFirst
    rs.MoveNext
    WriteLog "  at " & VS(rs!Name.Value)
    o.Poke 2, 2, "Bert"
    Er "poke"
    WriteLog "  now " & VS(rs!Name.Value)
    rs.Resync adAffectCurrent
    Er "resync"
    WriteLog "  resync " & VS(rs!Name.Value)
    rs.MoveFirst
    rs.MoveNext
    WriteLog "  moved " & VS(rs!Name.Value)
    o.PokeDelete 1
    Er "pokedelete"
    WriteLog "  count=" & rs.RecordCount
    RsRows rs
    o.Arrive 1
    Er "arrive"
    WriteLog "  count=" & rs.RecordCount
    RsRows rs
    rs.Close
End Sub

Private Sub TestAsync(ByVal loc As Long)
    Dim rs As ADODB.Recordset, o As Object
    On Error Resume Next
    WriteLog "== asynchronous provider, cursor location " & loc
    Set rs = OpenRs("async", loc, adOpenKeyset, adLockOptimistic)
    Set o = Ctl.Last
    WriteLog "  state=" & rs.State & " count=" & rs.RecordCount
    RsRows rs
    o.Arrive 2
    Er "arrive"
    WriteLog "  count=" & rs.RecordCount
    RsRows rs
    o.Complete 0
    Er "complete"
    WriteLog "  count=" & rs.RecordCount & " state=" & rs.State
    RsRows rs
    rs.Close
    Er "close"
End Sub

Private Sub TestErrors()
    Dim rs As ADODB.Recordset, m As Variant
    On Error Resume Next
    WriteLog "== errors"
    For Each m In Array("raise", "nothing", "string", "nosuch")
        WriteLog "-- member " & m
        Set rs = OpenRs(m)
        WriteLog "  state=" & rs.State
    Next
    For Each m In Array("getRowCount", "getColumnCount", "addOLEDBSimpleProviderListener", "getVariant", "setVariant", "insertRows", "deleteRows")
        WriteLog "-- provider fails in " & m
        Ctl.Fail = m
        Set rs = OpenRs("bad", adUseServer, adOpenKeyset, adLockOptimistic)
        WriteLog "  state=" & rs.State
        If rs.State = 1 Then
            rs.MoveFirst
            Er "movefirst"
            WriteLog "  name=" & VS(rs!Name.Value)
            Er "read"
            rs!Name = "X"
            Er "let"
            rs.Update
            Er "update"
            rs.CancelUpdate
            Er "cancel"
            rs.AddNew Array("Name"), Array("Y")
            Er "addnew"
            rs.CancelUpdate
            rs.MoveFirst
            rs.Delete
            Er "delete"
            rs.Close
        End If
    Next
    Ctl.Fail = ""
End Sub
