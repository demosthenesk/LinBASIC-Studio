Attribute VB_Name = "ModSaveS"
Option Explicit

' d_save64s (LinBASIC Studio, Phase 64 part 4): UpdateBatch of a recordset opened from a saved file against a real SQL
' Server (SQLOLEDB, a client cursor): the file of a recordset of a table, its changes saved and not sent, UpdateBatch
' without a connection (MSPersist), after ActiveConnection is set (the changes go to the base table the file names),
' and a conflict. The server comes from server.txt next to the program (Data Source, SQL user, password); without it the
' test only writes SKIP. Its table lbsv64_items is made in tempdb and dropped at the end.

Private Const PXML = 1
Private Const PADTG = 0
Private gCn As ADODB.Connection

Private Sub ChkE(ByVal what As String)
    If Err.Number <> 0 Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
        Err.Clear
    End If
End Sub

Private Function FileBytes(ByVal p As String) As Variant
    Dim f As Integer, b() As Byte
    f = FreeFile
    Open p For Binary Access Read As #f
    If LOF(f) > 0 Then
        ReDim b(LOF(f) - 1)
        Get #f, , b
        FileBytes = b
    Else
        FileBytes = Empty
    End If
    Close #f
End Function

' a file as text lines: CR LF ends a line, other bytes below 32 or above 126 as \xNN
Private Sub DumpText(ByVal p As String, ByVal title As String)
    Dim b As Variant, i As Long, s As String, c As Integer
    b = FileBytes(p)
    Out "  " & title & " (" & FileLen(p) & " bytes):"
    If IsEmpty(b) Then Exit Sub
    s = ""
    For i = 0 To UBound(b)
        c = b(i)
        If c = 13 And i < UBound(b) Then
            If b(i + 1) = 10 Then
                Out "  |" & s
                s = ""
                i = i + 1
                GoTo nxt
            End If
        End If
        If c < 32 Or c > 126 Or c = 92 Then s = s & "\x" & Right$("0" & Hex$(c), 2) Else s = s & Chr$(c)
nxt:
    Next
    If s <> "" Then Out "  |" & s
End Sub

Private Sub DumpHex(ByVal p As String, ByVal title As String)
    Dim b As Variant, i As Long, s As String
    b = FileBytes(p)
    Out "  " & title & " (" & FileLen(p) & " bytes):"
    If IsEmpty(b) Then Exit Sub
    For i = 0 To UBound(b)
        s = s & Right$("0" & Hex$(b(i)), 2)
        If (i + 1) Mod 32 = 0 Then
            Out "  #" & s
            s = ""
        End If
    Next
    If s <> "" Then Out "  #" & s
End Sub

Private Sub Gone(ByVal p As String)
    If Dir(p) <> "" Then Kill p
End Sub

' where the recordset is, then its rows (with their Status) from the first one
Private Sub Rows(rs As ADODB.Recordset, ByVal title As String)
    Dim s As String, f As ADODB.Field, n As Long
    On Error Resume Next
    s = "  -- " & title & ": RecordCount " & rs.RecordCount & " at "
    If rs.EOF And rs.BOF Then
        s = s & "<empty>"
    ElseIf rs.EOF Then
        s = s & "<eof>"
    ElseIf rs.BOF Then
        s = s & "<bof>"
    Else
        s = s & rs.AbsolutePosition & " ID " & V(rs.Fields(0).Value) & " Status " & rs.Status
    End If
    ChkE "where"
    Out s
    If Not (rs.BOF And rs.EOF) Then rs.MoveFirst
    ChkE "movefirst"
    Do While Not rs.EOF
        s = "    "
        For Each f In rs.Fields
            s = s & " " & V(f.Value)
        Next
        Out s & " Status " & rs.Status
        rs.MoveNext
        n = n + 1
        If n > 30 Then Exit Do
    Loop
    ChkE "rows"
End Sub

Private Sub Table(ByVal title As String)
    Dim r As ADODB.Recordset, s As String, f As ADODB.Field
    On Error Resume Next
    Set r = gCn.Execute("select ID, Name, Qty from lbsv64_items order by ID")
    ChkE "table"
    Out "  == table lbsv64_items " & title
    Do While Not r.EOF
        s = "    "
        For Each f In r.Fields
            s = s & " " & V(f.Value)
        Next
        Out s
        r.MoveNext
    Loop
    r.Close
    ChkE "table rows"
End Sub

Private Sub Reset()
    On Error Resume Next
    gCn.Execute "delete from lbsv64_items"
    gCn.Execute "insert into lbsv64_items (ID, Name, Qty) values (1, 'Ann', 3)"
    gCn.Execute "insert into lbsv64_items (ID, Name, Qty) values (2, 'Bob', 1)"
    gCn.Execute "insert into lbsv64_items (ID, Name, Qty) values (3, 'Cy', 5)"
    gCn.Execute "insert into lbsv64_items (ID, Name, Qty) values (4, 'Dee', 2)"
    ChkE "reset"
End Sub

Private Sub GoID(rs As ADODB.Recordset, ByVal id As Long)
    rs.MoveFirst
    Do While Not rs.EOF
        If rs.Fields(0).Value = id Then Exit Sub
        rs.MoveNext
    Loop
End Sub

' the changes of the saved-file parts: Ann -> Ann2, Bob deleted, a new row 10
Private Sub Change(r As ADODB.Recordset)
    On Error Resume Next
    GoID r, 1
    r.Fields("Name").Value = "Ann2"
    r.Update
    GoID r, 2
    r.Delete
    r.AddNew Array("ID", "Name", "Qty"), Array(10, "New", 7)
    ChkE "changes"
End Sub

Private Sub Persisted(ByVal stem As String, ByVal ext As String)
    Dim r As ADODB.Recordset, p As String
    On Error Resume Next
    p = App.Path & "\" & stem & ext

    Out "==== " & stem & ext & ": UpdateBatch without a connection"
    Reset
    Set r = New ADODB.Recordset
    r.Open p, "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
    ChkE "open"
    Out "  ActiveConnection " & V(r.ActiveConnection)
    ChkE "activeconnection"
    Change r
    r.UpdateBatch
    ChkE "updatebatch"
    Rows r, "after UpdateBatch"
    r.Filter = adFilterPendingRecords
    Out "  pending " & r.RecordCount
    r.Filter = adFilterNone
    Gone App.Path & "\again.xml"
    r.Save App.Path & "\again.xml", PXML
    ChkE "save"
    DumpText App.Path & "\again.xml", "again.xml"
    Out "  ActiveConnection = SQL Server, UpdateBatch"
    Set r.ActiveConnection = gCn
    ChkE "set activeconnection"
    r.UpdateBatch
    ChkE "updatebatch 2"
    Rows r, "after UpdateBatch with a connection"
    Table "(nothing sent)"
    r.Close
    ChkE "close"

    Out "==== " & stem & ext & ": ActiveConnection = SQL Server, UpdateBatch"
    Reset
    Set r = New ADODB.Recordset
    If ext = ".adtg" Then r.Open p Else r.Open p, , , , adCmdFile
    ChkE "open"
    Change r
    Set r.ActiveConnection = gCn
    ChkE "set activeconnection"
    Out "  ActiveConnection " & V(r.ActiveConnection) & " LockType " & r.LockType & " CursorType " & r.CursorType
    r.UpdateBatch
    ChkE "updatebatch"
    Rows r, "after UpdateBatch"
    Table "after UpdateBatch"
    Set r.ActiveConnection = Nothing
    ChkE "disconnect"
    Gone App.Path & "\sent.xml"
    r.Save App.Path & "\sent.xml", PXML
    ChkE "save"
    DumpText App.Path & "\sent.xml", "sent.xml"
    r.Close
End Sub

Sub Main()
    Dim rs As ADODB.Recordset, r As ADODB.Recordset, f As Integer, ds As String, u As String, pw As String
    OpenOut "d_save64s"
    If Dir(App.Path & "\server.txt") = "" Then
        Out "SKIP no server.txt"
        CloseOut
        Exit Sub
    End If
    f = FreeFile
    Open App.Path & "\server.txt" For Input As #f
    Line Input #f, ds
    Line Input #f, u
    Line Input #f, pw
    Close #f
    On Error Resume Next
    Set gCn = New ADODB.Connection
    gCn.CursorLocation = adUseClient
    gCn.Open "Provider=SQLOLEDB;Data Source=" & ds & ";User ID=" & u & ";Password=" & pw & ";Initial Catalog=tempdb"
    If Err.Number Then ChkE "open": CloseOut: Exit Sub
    gCn.Execute "if object_id('lbsv64_items') is not null drop table lbsv64_items"
    gCn.Execute "create table lbsv64_items (ID int not null primary key, Name varchar(20) null, Qty int null)"
    ChkE "create"
    Reset

    Out "==== SQL Server: the table and the saved files"
    Set rs = New ADODB.Recordset
    rs.Open "select ID, Name, Qty from lbsv64_items order by ID", gCn, adOpenStatic, adLockBatchOptimistic
    ChkE "open"
    Gone App.Path & "\items.xml"
    Gone App.Path & "\items.adtg"
    rs.Save App.Path & "\items.xml", PXML
    rs.Save App.Path & "\items.adtg", PADTG
    ChkE "save"
    DumpText App.Path & "\items.xml", "items.xml"
    DumpHex App.Path & "\items.adtg", "items.adtg"

    Out "==== changes saved, not sent"
    Change rs
    Gone App.Path & "\pend.xml"
    Gone App.Path & "\pend.adtg"
    rs.Save App.Path & "\pend.xml", PXML
    rs.Save App.Path & "\pend.adtg", PADTG
    ChkE "save pend"
    DumpText App.Path & "\pend.xml", "pend.xml"
    DumpHex App.Path & "\pend.adtg", "pend.adtg"
    rs.CancelBatch
    rs.Close
    ChkE "close"
    Table "(nothing sent)"

    Persisted "items", ".xml"
    Persisted "items", ".adtg"

    Out "==== pend.xml: the changes it carries, sent"
    Reset
    Set r = New ADODB.Recordset
    r.Open App.Path & "\pend.xml", "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
    ChkE "open"
    r.Filter = adFilterPendingRecords
    Out "  pending " & r.RecordCount
    r.Filter = adFilterNone
    Set r.ActiveConnection = gCn
    ChkE "set activeconnection"
    r.UpdateBatch
    ChkE "updatebatch"
    Rows r, "after UpdateBatch"
    Table "after UpdateBatch"
    r.Close

    Out "==== pend.adtg: a conflict (the row changed in the table since)"
    Reset
    gCn.Execute "update lbsv64_items set Name = 'Zed' where ID = 1"
    ChkE "update"
    Set r = New ADODB.Recordset
    r.Open App.Path & "\pend.adtg", "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
    ChkE "open"
    Set r.ActiveConnection = gCn
    r.UpdateBatch
    ChkE "updatebatch"
    Rows r, "after UpdateBatch"
    r.Filter = adFilterConflictingRecords
    Out "  conflicting " & r.RecordCount
    r.Filter = adFilterNone
    Table "after UpdateBatch"
    r.Close
    ChkE "close"

    gCn.Execute "drop table lbsv64_items"
    gCn.Close
    Set gCn = Nothing
    Gone App.Path & "\again.xml"
    Gone App.Path & "\sent.xml"
    Out "end"
    CloseOut
End Sub
