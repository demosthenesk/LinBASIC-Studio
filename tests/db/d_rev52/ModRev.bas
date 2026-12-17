Attribute VB_Name = "ModRev"
Option Explicit
' Phase 52 reverse check: VB6/Jet reads the HTML and Lotus files of a folder (ours = LinBASIC's, jet = Jet's)

Private gF As Integer, gDir As String

Private Sub Out(ByVal s As String)
    Print #gF, Replace(s, gDir, "<dir>")
End Sub

Private Function V(ByVal x As Variant) As String
    If IsNull(x) Then V = "<null>": Exit Function
    Select Case VarType(x)
    Case vbDate: V = "#" & Format$(x, "yyyy-mm-dd hh:nn:ss") & "#"
    Case vbString: V = "'" & x & "'"
    Case vbBoolean: V = IIf(x, "True", "False")
    Case Else: V = Trim$(Str$(x))
    End Select
End Function

Private Sub DumpDb(ByVal path As String, ByVal con As String)
    Dim db As DAO.Database, t As DAO.TableDef, rs As DAO.Recordset, f As DAO.Field, s As String
    On Error Resume Next
    Set db = DBEngine.OpenDatabase(path, False, True, con)
    If Err.Number Then Out "! open " & path & ": " & Err.Number & " " & Err.Description: Err.Clear: Exit Sub
    Out "== " & Mid$(path, InStrRev(path, "\") + 1) & " " & con
    For Each t In db.TableDefs
        Out " table [" & t.Name & "]"
        Set rs = db.OpenRecordset("SELECT * FROM [" & t.Name & "]", dbOpenSnapshot)
        If Err.Number Then
            Out "  ! " & Err.Number & " " & Err.Description: Err.Clear
        Else
            s = ""
            For Each f In rs.Fields: s = s & " " & f.Name & ":" & f.Type & "/" & f.Size: Next
            Out "  fields" & s
            Do While Not rs.EOF
                s = ""
                For Each f In rs.Fields: s = s & "|" & V(f.Value): Next
                Out "  " & s
                rs.MoveNext
            Loop
            rs.Close
        End If
    Next
    db.Close
End Sub

Private Sub DoDir(ByVal sub_ As String, ByVal pat As String, ByVal con As String)
    Dim n() As String, c As Integer, f As String, i As Integer, j As Integer, x As String
    f = Dir$(gDir & "\" & sub_ & "\" & pat)
    Do While Len(f)
        ReDim Preserve n(c): n(c) = f: c = c + 1
        f = Dir$
    Loop
    For i = 0 To c - 2
        For j = i + 1 To c - 1
            If LCase$(n(j)) < LCase$(n(i)) Then x = n(i): n(i) = n(j): n(j) = x
        Next
    Next
    For i = 0 To c - 1
        DumpDb gDir & "\" & sub_ & "\" & n(i), con
    Next
End Sub

Sub Main()
    Dim w As Variant
    gDir = App.Path
    On Error Resume Next
    MkDir gDir & "\expected"
    On Error GoTo 0
    gF = FreeFile
    Open gDir & "\expected\d_rev52.txt" For Output As #gF
    For Each w In Array("jet", "ours")
        Out "######## " & w
        DoDir w & "\h52", "*.htm*", "HTML Import;"
        DoDir w & "\wk1", "*.wk1", "Lotus WK1;"
        DoDir w & "\wk3", "*.wk3", "Lotus WK3;"
    Next
    Close #gF
End Sub
