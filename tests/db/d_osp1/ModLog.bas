Attribute VB_Name = "ModLog"
Option Explicit
' Phase 66: classes of the program itself (no ActiveX DLL): a data source class whose data members are OLE DB
' Simple Providers given to Recordset.DataSource and to a BindingCollection (VB6 asks the provider nothing)

Public Function LogPath() As String
    LogPath = App.Path & "\expected\d_osp1.txt"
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

Sub Main()
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(LogPath) <> "" Then Kill LogPath
    WriteLog "start"
    TestOpen
    TestErrors
    TestBind
    WriteLog "end"
End Sub

Private Sub TestOpen()
    Dim src As New CSrc, rs As ADODB.Recordset
    On Error Resume Next
    WriteLog "== open: DataMember, DataSource"
    Set rs = New ADODB.Recordset
    WriteLog "  before state=" & rs.State
    rs.DataMember = ""
    Er "datamember"
    Set rs.DataSource = src
    Er "datasource"
    WriteLog "  after set: state=" & rs.State & " listeners=" & src.Osp("").ListenerCount
    If rs.State = 1 Then RsInfo rs
    RsRows rs
    WriteLog "  close"
    rs.Close
    Er "close"
    WriteLog "  closed: listeners=" & src.Osp("").ListenerCount
    WriteLog "== open: member adors (an ADO Recordset)"
    Set rs = New ADODB.Recordset
    rs.DataMember = "adors"
    Set rs.DataSource = src
    Er "datasource adors"
    WriteLog "  state=" & rs.State
    RsRows rs
    WriteLog "== open: member main"
    Set rs = New ADODB.Recordset
    rs.DataMember = "main"
    Set rs.DataSource = src
    Er "datasource main"
    WriteLog "  count=" & rs.RecordCount & " first=" & VS(rs!Name.Value)
    Er "first"
    Set rs = Nothing
    WriteLog "  released: listeners=" & src.Osp("").ListenerCount
End Sub

Private Sub TestErrors()
    Dim src As New CSrc, rs As ADODB.Recordset, m As Variant
    On Error Resume Next
    WriteLog "== errors"
    For Each m In Array("raise", "nothing", "string", "nosuch")
        WriteLog "-- member " & m
        Set rs = New ADODB.Recordset
        rs.DataMember = m
        Er "datamember"
        Set rs.DataSource = src
        Er "datasource"
        WriteLog "  state=" & rs.State
    Next
End Sub

Private Sub TestBind()
    Dim src As New CSrc, bc As New BindingCollection, t As New CTarget
    On Error Resume Next
    WriteLog "== BindingCollection"
    Set bc.DataSource = src
    Er "datasource"
    bc.Add t, "Name", "Name"
    Er "add"
    bc.Add t, "Born", "Born"
    Er "add born"
    WriteLog "  t=" & t.Name & "/" & t.Born
    t.Name = "Annie"
    Er "let"
    bc.UpdateControls
    Er "updatecontrols"
    WriteLog "  t=" & t.Name & " osp=" & src.Osp("").Dump
    src.Osp("").Poke 1, 2, "Ann"
    WriteLog "  poked t=" & t.Name
    bc.DataMember = "fresh"
    Er "member"
    WriteLog "  fresh t=" & t.Name
    Set bc = Nothing
    WriteLog "  released listeners=" & src.Osp("").ListenerCount
End Sub
