Attribute VB_Name = "ModAdoIsam"
Option Explicit
' Phase 28 oracle i13: the ISAMs of Jet through ADO (Microsoft.Jet.OLEDB.4.0, Extended Properties): a table made,
' rows added by SQL and by a Recordset, read again; the errors.
Private gF As Integer

Private Sub Out(ByVal s As String)
    Print #gF, Replace(s, App.Path, "<dir>")
End Sub

Private Function V(ByVal x As Variant) As String
    If IsNull(x) Then V = "<null>": Exit Function
    If IsEmpty(x) Then V = "<empty>": Exit Function
    Select Case VarType(x)
    Case vbDate: V = "#" & Format$(x, "yyyy-mm-dd hh:nn:ss") & "#"
    Case vbString: V = "'" & x & "'"
    Case vbBoolean: V = IIf(x, "True", "False")
    Case vbByte, vbInteger, vbLong, vbSingle, vbDouble, vbCurrency, vbDecimal: V = Trim$(Str$(x))
    Case Else: V = "<" & TypeName(x) & ">"
    End Select
End Function

Private Sub Ex(ByVal cn As ADODB.Connection, ByVal sql As String)
    Dim n As Long
    On Error Resume Next
    cn.Execute sql, n, adExecuteNoRecords
    If Err.Number Then Out "  ! " & sql & ": " & Hex$(Err.Number) & " " & Err.Description: Err.Clear Else Out "  ok " & sql & " (" & n & ")"
End Sub

Private Sub Dump(ByVal cn As ADODB.Connection, ByVal sql As String)
    Dim rs As ADODB.Recordset, s As String, i As Integer
    On Error Resume Next
    Set rs = New ADODB.Recordset
    rs.Open sql, cn, adOpenStatic, adLockReadOnly
    If Err.Number Then Out "  ! open " & sql & ": " & Hex$(Err.Number) & " " & Err.Description: Err.Clear: Exit Sub
    s = ""
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & ":" & rs.Fields(i).Type & "/" & rs.Fields(i).DefinedSize
    Next
    Out "  " & sql & " ->" & s
    Do While Not rs.EOF
        s = ""
        For i = 0 To rs.Fields.Count - 1
            s = s & IIf(i, "|", "") & V(rs.Fields(i).Value)
        Next
        Out "    " & s
        rs.MoveNext
    Loop
    rs.Close
End Sub

Private Sub AddRow(ByVal cn As ADODB.Connection, ByVal tn As String)
    Dim rs As ADODB.Recordset
    On Error Resume Next
    Set rs = New ADODB.Recordset
    rs.Open tn, cn, adOpenKeyset, adLockOptimistic, adCmdTable
    If Err.Number Then Out "  ! open " & tn & ": " & Hex$(Err.Number) & " " & Err.Description: Err.Clear: Exit Sub
    Out "  supports AddNew " & rs.Supports(adAddNew) & ", Update " & rs.Supports(adUpdate)
    rs.AddNew
    rs.Fields(0).Value = 9
    rs.Fields(1).Value = "added"
    rs.Update
    If Err.Number Then Out "  ! AddNew: " & Hex$(Err.Number) & " " & Err.Description: Err.Clear Else Out "  ok AddNew"
    rs.Close
End Sub

Private Sub One(ByVal title As String, ByVal src As String, ByVal ext As String, ByVal tn As String)
    Dim cn As ADODB.Connection
    Out "== " & title
    Set cn = New ADODB.Connection
    On Error Resume Next
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & src & ";Extended Properties=""" & ext & """"
    If Err.Number Then Out "  ! Open: " & Hex$(Err.Number) & " " & Err.Description: Err.Clear: Exit Sub
    On Error GoTo 0
    Ex cn, "CREATE TABLE " & tn & " (ID INTEGER, Name TEXT(20))"
    Ex cn, "INSERT INTO " & tn & " VALUES (1, 'Alpha')"
    Ex cn, "INSERT INTO " & tn & " VALUES (2, 'Ελληνικά')"
    AddRow cn, tn
    Dump cn, "SELECT * FROM " & tn
    Ex cn, "UPDATE " & tn & " SET Name = 'Beta' WHERE ID = 2"
    Dump cn, "SELECT * FROM " & tn & " ORDER BY ID"
    cn.Close
    ' (again: what the file has)
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & src & ";Extended Properties=""" & ext & """"
    Dump cn, "SELECT * FROM " & tn & " ORDER BY ID"
    cn.Close
End Sub

Private Sub Fresh(ByVal d As String)
    On Error Resume Next
    MkDir d
    Kill d & "\*.*"
    Err.Clear
End Sub

Sub Main()
    Dim o As String
    gF = FreeFile
    Open App.Path & "\expected\d_adoisam.txt" For Output As #gF
    o = App.Path & "\out"
    Fresh o
    Fresh o & "\dbf": Fresh o & "\pdx": Fresh o & "\txt"
    One "dBASE IV", o & "\dbf", "dBASE IV", "People"
    One "Paradox 5.x", o & "\pdx", "Paradox 5.x", "People"
    One "Excel 8.0", o & "\book.xls", "Excel 8.0;HDR=Yes", "People"
    One "Text", o & "\txt", "Text;HDR=Yes;FMT=Delimited", "People#txt"
    One "Paradox 7.x", o & "\pdx", "Paradox 7.x", "People"
    ' (Lotus WK3: an ISAM of Jet that LinBASIC does not have: out)
    Out "== end"
    Close #gF
End Sub
