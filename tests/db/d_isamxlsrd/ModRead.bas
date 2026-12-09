Attribute VB_Name = "ModRead"
Option Explicit
' Phase 28 oracle i7: the Excel workbooks LinBASIC made (ours36 / ours35), read by Jet (here: by LinBASIC).

Private gF As Integer, gV As String

Private Sub Out(ByVal s As String)
    Print #gF, Replace(s, App.Path, "<dir>")
End Sub

Private Sub Chk(ByVal what As String)
    If Err.Number Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description
        Err.Clear
    Else
        Out "  ok " & what
    End If
End Sub

Private Function V(ByVal x As Variant) As String
    If IsNull(x) Then V = "<null>": Exit Function
    If IsEmpty(x) Then V = "<empty>": Exit Function
    Select Case VarType(x)
    Case vbDate: V = "#" & Format$(x, "yyyy-mm-dd hh:nn:ss") & "#"
    Case vbString: V = "'" & Left$(x, 40) & IIf(Len(x) > 40, "...(" & Len(x) & ")", "") & "'"
    Case vbBoolean: V = IIf(x, "True", "False")
    Case vbByte, vbInteger, vbLong, vbSingle, vbDouble, vbCurrency, vbDecimal: V = Trim$(Str$(x))
    Case Else: V = "<" & TypeName(x) & ">"
    End Select
End Function

Private Sub JetRead(ByVal f As String, ByVal kind As String)
    Dim db As DAO.Database, t As DAO.TableDef, fl As DAO.Field, rs As DAO.Recordset, s As String, i As Integer, n As Long
    Out "-- Jet " & kind & " " & f
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(f, False, True, kind & ";")
    If Err.Number Then Chk "OpenDatabase": Exit Sub
    s = ""
    For Each t In db.TableDefs
        s = s & " [" & t.Name & "]"
    Next
    Out "  tables:" & s
    For Each t In db.TableDefs
        s = ""
        For Each fl In t.Fields
            s = s & " " & fl.Name & ":" & fl.Type & "/" & fl.Size
        Next
        Out "  table " & t.Name & ":" & s
        Set rs = db.OpenRecordset("SELECT * FROM [" & t.Name & "]", dbOpenSnapshot)
        If Err.Number Then
            Chk "open"
        Else
            n = 0
            Do While Not rs.EOF And n < 6
                s = ""
                For i = 0 To rs.Fields.Count - 1
                    s = s & IIf(i, "|", "") & V(rs.Fields(i).Value)
                Next
                Out "    " & s
                rs.MoveNext
                n = n + 1
            Loop
            If Err.Number Then Chk "read"
            rs.Close
        End If
    Next
    db.Close
    Err.Clear
End Sub

Private Sub XlRead(xl As Object, ByVal f As String)
    Dim wb As Object, ws As Object, c As Object, nm As Object, s As String, n As Long
    Out "-- Excel " & f
    On Error Resume Next
    Set wb = xl.Workbooks.Open(f, 0, True)
    If Err.Number Then Chk "Open": Exit Sub
    For Each ws In wb.Worksheets
        Out "  sheet " & ws.Name & " " & ws.UsedRange.Address
        s = "": n = 0
        For Each c In ws.UsedRange.Cells
            If Not IsEmpty(c.Value) Then
                s = s & " " & c.Address(False, False) & "=" & V(c.Value)
                n = n + 1
                If n Mod 6 = 0 Then Out "   " & s: s = ""
                If n > 48 Then Exit For
            End If
        Next
        If Len(s) Then Out "   " & s
    Next
    For Each nm In wb.Names
        Out "  name " & nm.Name & " " & nm.RefersTo
    Next
    wb.Close False
    Chk "read"
End Sub

Sub Main()
    Dim base As String, xl As Object, kinds As Variant, files As Variant, i As Integer
    gV = IIf(Left$(DBEngine.Version, 3) = "3.6", "36", "35")
    gF = FreeFile
    Open App.Path & "\expected\d_isamxlsrd" & IIf(gV = "35", "35", "") & ".txt" For Output As #gF
    Out "DAO " & DBEngine.Version
    base = App.Path & "\ours" & gV & "\"
    files = Array("x8.xls", "x5.xls", "x4.xls", "x3.xls")
    kinds = Array("Excel 8.0", "Excel 5.0", "Excel 4.0", "Excel 3.0")
    For i = 0 To 3
        JetRead base & files(i), kinds(i)
    Next
    Out "== end"
    Close #gF
End Sub
