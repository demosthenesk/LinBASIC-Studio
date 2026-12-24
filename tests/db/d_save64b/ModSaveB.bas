Attribute VB_Name = "ModSaveB"
Option Explicit

' d_save64b (LinBASIC Studio, Phase 64 part 4): CancelBatch of a deleted row of a recordset of the program with Sort
' and Filter set, and UpdateBatch of a recordset opened from a saved file (adPersistXML / adPersistADTG): without a
' connection, then after ActiveConnection is set to a Jet connection (the changes go to the table the file names:
' rs:basetable / basecolumn / keycolumn), a saved file with changes not yet sent, and a conflict.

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
    Set r = gCn.Execute("select ID, Name, Qty from Items order by ID")
    ChkE "table"
    Out "  == table Items " & title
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
    gCn.Execute "delete from Items"
    gCn.Execute "insert into Items (ID, Name, Qty) values (1, 'Ann', 3)"
    gCn.Execute "insert into Items (ID, Name, Qty) values (2, 'Bob', 1)"
    gCn.Execute "insert into Items (ID, Name, Qty) values (3, 'Cy', 5)"
    gCn.Execute "insert into Items (ID, Name, Qty) values (4, 'Dee', 2)"
    ChkE "reset"
End Sub

' a recordset of the program: ID, Name, Qty with five rows, sent (UpdateBatch)
Private Function Fab() As ADODB.Recordset
    Dim rs As New ADODB.Recordset, i As Integer
    rs.CursorLocation = adUseClient
    rs.Fields.Append "ID", adInteger
    rs.Fields.Append "Name", adVarChar, 10, adFldIsNullable
    rs.Fields.Append "Qty", adInteger, , adFldIsNullable
    rs.Open , , adOpenStatic, adLockBatchOptimistic
    rs.AddNew Array("ID", "Name", "Qty"), Array(1, "Ann", 3)
    rs.AddNew Array("ID", "Name", "Qty"), Array(2, "Bob", 1)
    rs.AddNew Array("ID", "Name", "Qty"), Array(3, "Cy", 5)
    rs.AddNew Array("ID", "Name", "Qty"), Array(4, "Dee", 2)
    rs.AddNew Array("ID", "Name", "Qty"), Array(5, "Eve", 4)
    rs.UpdateBatch
    Set Fab = rs
End Function

Private Sub GoID(rs As ADODB.Recordset, ByVal id As Long)
    rs.MoveFirst
    Do While Not rs.EOF
        If rs.Fields(0).Value = id Then Exit Sub
        rs.MoveNext
    Loop
End Sub

Private Sub CancelParts()
    Dim rs As ADODB.Recordset
    On Error Resume Next
    Out "==== CancelBatch of a deleted row with Sort"
    Set rs = Fab()
    ChkE "fab"
    rs.Sort = "Qty DESC"
    ChkE "sort"
    Rows rs, "sorted by Qty DESC"
    GoID rs, 5
    rs.Delete
    ChkE "delete"
    Rows rs, "Eve deleted (sorted)"
    GoID rs, 2
    rs.CancelBatch
    ChkE "cancelbatch"
    Rows rs, "after CancelBatch (sorted)"
    rs.Sort = ""
    ChkE "sort off"
    Rows rs, "Sort off"

    Out "==== CancelBatch of a deleted row with Filter"
    rs.Filter = "Qty > 2"
    ChkE "filter"
    Rows rs, "Filter Qty > 2"
    GoID rs, 3
    rs.Delete
    ChkE "delete"
    Rows rs, "Cy deleted (filtered)"
    rs.CancelBatch
    ChkE "cancelbatch"
    Rows rs, "after CancelBatch (filtered)"
    rs.Filter = adFilterNone
    Rows rs, "Filter off"

    Out "==== deleted under a Filter, cancelled without it"
    rs.Filter = "Name = 'Dee'"
    rs.MoveFirst
    rs.Delete
    ChkE "delete"
    rs.Filter = adFilterNone
    Rows rs, "Dee deleted, Filter off"
    rs.CancelBatch
    ChkE "cancelbatch"
    Rows rs, "after CancelBatch"

    Out "==== deleted under one Sort, cancelled under another"
    rs.Sort = "Name"
    rs.MoveLast
    rs.Delete
    ChkE "delete"
    rs.Sort = "ID DESC"
    Rows rs, "last by Name deleted, sorted by ID DESC"
    rs.CancelBatch
    ChkE "cancelbatch"
    Rows rs, "after CancelBatch (ID DESC)"
    rs.Sort = ""

    Out "==== two deleted rows under a Filter, CancelBatch adAffectGroup"
    rs.Filter = "Qty < 3"
    rs.MoveFirst
    rs.Delete
    rs.MoveNext
    If Not rs.EOF Then rs.Delete
    ChkE "delete"
    Rows rs, "deleted (Qty < 3)"
    rs.CancelBatch adAffectGroup
    ChkE "cancelbatch group"
    Rows rs, "after CancelBatch adAffectGroup"
    rs.Filter = adFilterNone
    Rows rs, "Filter off"

    Out "==== a change, a new row and a deleted row under Sort, Filter pending"
    rs.Sort = "Name DESC"
    GoID rs, 1
    rs.Fields("Name").Value = "Abe"
    rs.Update
    rs.AddNew Array("ID", "Name", "Qty"), Array(6, "Fay", 9)
    GoID rs, 4
    rs.Delete
    ChkE "changes"
    rs.Filter = adFilterPendingRecords
    Rows rs, "pending"
    rs.Filter = adFilterNone
    Rows rs, "all (Name DESC)"
    rs.CancelBatch
    ChkE "cancelbatch"
    Rows rs, "after CancelBatch (Name DESC)"
    rs.Sort = ""
    Rows rs, "Sort off"

    Out "==== CancelBatch adAffectCurrent, and adAffectGroup with adFilterPendingRecords"
    GoID rs, 2
    rs.Fields("Qty").Value = 20
    rs.Update
    GoID rs, 3
    rs.Delete
    GoID rs, 5
    rs.Fields("Name").Value = "Eva"
    rs.Update
    ChkE "changes"
    rs.CancelBatch adAffectCurrent
    ChkE "cancelbatch current"
    Rows rs, "after CancelBatch adAffectCurrent (on Eva)"
    rs.Filter = adFilterPendingRecords
    Rows rs, "pending"
    rs.MoveFirst
    rs.CancelBatch adAffectGroup
    ChkE "cancelbatch group"
    Rows rs, "after CancelBatch adAffectGroup (pending)"
    rs.Filter = adFilterNone
    Rows rs, "Filter off"
    rs.Close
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
    Out "  ActiveConnection = Jet, UpdateBatch"
    Set r.ActiveConnection = gCn
    ChkE "set activeconnection"
    r.UpdateBatch
    ChkE "updatebatch 2"
    Rows r, "after UpdateBatch with a connection"
    Table "(nothing sent)"
    r.Close
    ChkE "close"

    Out "==== " & stem & ext & ": ActiveConnection = Jet, UpdateBatch"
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
    Dim rs As ADODB.Recordset, p As String, r As ADODB.Recordset
    On Error Resume Next
    OpenOut "d_save64b"

    CancelParts

    Out "==== Jet: the table and the saved files"
    p = App.Path & "\sb64.mdb"
    Gone p
    FileCopy App.Path & "\BIBLIO.MDB", p
    ChkE "copy"
    Set gCn = New ADODB.Connection
    gCn.CursorLocation = adUseClient
    gCn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p
    ChkE "jet"
    gCn.Execute "create table Items (ID integer constraint pkItems primary key, Name text(20), Qty integer)"
    ChkE "create"
    Reset
    Set rs = New ADODB.Recordset
    rs.Open "select ID, Name, Qty from Items order by ID", gCn, adOpenStatic, adLockBatchOptimistic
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
    gCn.Execute "update Items set Name = 'Zed' where ID = 1"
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

    gCn.Execute "drop table Items"
    gCn.Close
    Set gCn = Nothing
    Gone p
    Gone App.Path & "\again.xml"
    Gone App.Path & "\sent.xml"
    Out "end"
    CloseOut
End Sub
