Attribute VB_Name = "ModSave"
Option Explicit

' d_save64: ADO Recordset.Save (adPersistADTG = 0, adPersistXML = 1) and Recordset.Open of a saved file (the provider
' MSPersist, or no connection at all), a Stream as the target (LinBASIC Studio, Phase 64 part 3). The XML files are
' written into the output byte for byte; the ADTG files as hexadecimal.

Private Const PXML = 1
Private Const PADTG = 0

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

' a String as lines: CR LF ends a line, characters below 32 or above 126 as \uNNNN
Private Sub DumpStr(ByVal t As String, ByVal title As String)
    Dim i As Long, s As String, c As Long
    Out "  " & title & " (" & Len(t) & " characters):"
    For i = 1 To Len(t)
        c = AscW(Mid$(t, i, 1)) And &HFFFF&
        If c = 13 And Mid$(t, i + 1, 1) = vbLf Then
            Out "  |" & s
            s = ""
            i = i + 1
        ElseIf c < 32 Or c > 126 Or c = 92 Then
            s = s & "\u" & Right$("000" & Hex$(c), 4)
        Else
            s = s & ChrW$(c)
        End If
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

Private Sub ShowRs(rs As Object, ByVal title As String)
    Dim f As Object, s As String
    On Error Resume Next
    Out "  " & title & ": State " & rs.State & " RecordCount " & rs.RecordCount & " CursorType " & rs.CursorType & _
        " LockType " & rs.LockType & " CursorLocation " & rs.CursorLocation & " Fields " & rs.Fields.Count
    ChkE "props"
    For Each f In rs.Fields
        Out "    field " & f.Name & " Type " & f.Type & " DefinedSize " & f.DefinedSize & " Precision " & f.Precision & _
            " NumericScale " & f.NumericScale & " Attributes " & f.Attributes
    Next
    ChkE "fields"
    If rs.State = 1 Then
        If Not (rs.BOF And rs.EOF) Then rs.MoveFirst
        Do While Not rs.EOF
            s = ""
            For Each f In rs.Fields
                s = s & " " & V(f.Value)
            Next
            Out "    row" & s & " Status " & rs.Status
            rs.MoveNext
        Loop
        ChkE "rows"
    End If
End Sub

Private Sub Gone(ByVal p As String)
    If Dir(p) <> "" Then Kill p
End Sub

Private Sub SaveBoth(rs As Object, ByVal stem As String, ByVal title As String)
    Dim p As String
    p = App.Path & "\" & stem
    Gone p & ".xml"
    Gone p & ".adtg"
    Out "---- " & title
    rs.Save p & ".xml", PXML
    ChkE "save xml"
    DumpText p & ".xml", stem & ".xml"
    rs.Save p & ".adtg", PADTG
    ChkE "save adtg"
    DumpHex p & ".adtg", stem & ".adtg"
End Sub

Private Sub Reopen(ByVal stem As String)
    Dim r As New ADODB.Recordset, p As String
    p = App.Path & "\" & stem
    On Error Resume Next
    r.Open p & ".xml", "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
    ChkE "open xml"
    ShowRs r, stem & ".xml opened (MSPersist)"
    r.Close
    Set r = New ADODB.Recordset
    r.Open p & ".adtg", "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
    ChkE "open adtg"
    ShowRs r, stem & ".adtg opened (MSPersist)"
    r.Close
    Set r = New ADODB.Recordset
    r.Open p & ".adtg"
    ChkE "open adtg without a connection"
    ShowRs r, stem & ".adtg opened (no connection)"
    r.Close
    Set r = New ADODB.Recordset
    r.Open p & ".xml", , , , adCmdFile
    ChkE "open xml without a connection"
    ShowRs r, stem & ".xml opened (no connection, adCmdFile)"
    r.Close
End Sub

Sub Main()
    Dim rs As ADODB.Recordset, cn As ADODB.Connection, stm As Object, r2 As ADODB.Recordset, p As String, ro As Object
    On Error Resume Next
    OpenOut "d_save64"

    Out "==== a recordset of the program"
    Set rs = New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Fields.Append "ID", adInteger
    rs.Fields.Append "Name", adVarWChar, 20, adFldIsNullable
    rs.Fields.Append "Price", adCurrency, , adFldIsNullable
    rs.Fields.Append "Born", adDate, , adFldIsNullable
    rs.Fields.Append "Ok", adBoolean
    rs.Fields.Append "Ratio", adDouble, , adFldIsNullable
    rs.Fields.Append "Code", adChar, 4, adFldIsNullable
    rs.Fields.Append "Num", adNumeric, , adFldIsNullable
    rs.Fields("Num").Precision = 9
    rs.Fields("Num").NumericScale = 2
    rs.Open , , adOpenStatic, adLockBatchOptimistic
    ChkE "open"
    rs.AddNew Array("ID", "Name", "Price", "Born", "Ok", "Ratio", "Code", "Num"), _
        Array(1, "Apple <&> " & ChrW$(916), 12.5, DateSerial(2026, 12, 24) + TimeSerial(17, 45, 1), True, 0.25, "AB", 1234.56)
    rs.AddNew Array("ID", "Name", "Ok"), Array(2, "it's ""q""", False)
    rs.AddNew Array("ID", "Name", "Price", "Ok", "Ratio", "Num"), Array(3, "", -0.0001, True, -1E+300, -0.5)
    rs.UpdateBatch
    ChkE "add"
    ShowRs rs, "made"
    SaveBoth rs, "fab", "saved"
    Reopen "fab"

    Out "==== a saved file again (the existing file)"
    rs.Save App.Path & "\fab.xml", PXML
    ChkE "save again"

    Out "==== changes not sent (batch): saved, opened again"
    rs.MoveFirst
    rs.Fields("Name").Value = "Pear"
    rs.Update
    rs.MoveLast
    rs.Delete
    rs.AddNew Array("ID", "Name", "Ok"), Array(4, "Fig", True)
    ChkE "changes"
    SaveBoth rs, "chg", "saved with changes"
    Set r2 = New ADODB.Recordset
    r2.Open App.Path & "\chg.xml", "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
    ChkE "open chg"
    ShowRs r2, "chg.xml opened"
    r2.Filter = adFilterPendingRecords
    Out "  pending: " & r2.RecordCount
    r2.Filter = adFilterNone
    r2.Close
    Set r2 = New ADODB.Recordset
    r2.Open App.Path & "\chg.adtg", "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
    ChkE "open chg adtg"
    ShowRs r2, "chg.adtg opened"
    r2.Filter = adFilterPendingRecords
    Out "  pending: " & r2.RecordCount
    r2.Close
    ChkE "close"

    Out "==== a Stream as the target"
    Set stm = CreateObject("ADODB.Stream")
    stm.Open
    rs.CancelBatch
    ChkE "cancel"
    Set ro = rs                                 ' (ADO 2.0's type library: Save takes a file name only)
    ro.Save stm, PXML
    ChkE "save to stream"
    Out "  stream: Type " & stm.Type & " Size " & stm.Size & " Position " & stm.Position & " Charset " & stm.Charset
    stm.Position = 0
    DumpStr stm.ReadText, "stream text"
    ChkE "read stream"
    stm.Position = 0
    Set ro = New ADODB.Recordset
    ro.Open stm
    ChkE "open from stream"
    ShowRs ro, "opened from the stream"
    ro.Close
    stm.Close
    ChkE "close"

    Out "==== Jet (a client cursor)"
    Set cn = New ADODB.Connection
    cn.CursorLocation = adUseClient
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "\BIBLIO.MDB"
    ChkE "jet"
    Set r2 = New ADODB.Recordset
    r2.Open "select top 3 Au_ID, Author, [Year Born] from Authors order by Au_ID", cn, adOpenStatic, adLockBatchOptimistic
    ChkE "jet open"
    SaveBoth r2, "jet", "Jet saved"
    r2.Close
    cn.Close
    Reopen "jet"

    Out "==== errors"
    Set r2 = New ADODB.Recordset
    r2.Save App.Path & "\closed.xml", PXML
    ChkE "save of a closed recordset"
    r2.Open App.Path & "\none.xml", "Provider=MSPersist", , , adCmdFile
    ChkE "open of a missing file"
    p = App.Path & "\junk.xml"
    Gone p
    Open p For Output As #9
    Print #9, "not a recordset"
    Close #9
    r2.Open p, "Provider=MSPersist", , , adCmdFile
    ChkE "open of a file that is not a recordset"

    Out "end"
    CloseOut
End Sub
