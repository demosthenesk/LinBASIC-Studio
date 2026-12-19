Attribute VB_Name = "MCli"
Option Explicit
' Phase 54 (LinBASIC Studio): one transaction of COM+ over a Jet file (A.mdb), a SQLite file (B.db), a dBASE folder
' (C\T.dbf) and an ODBC data source (D.db through the SQLite ODBC driver; on Windows D.mdb through the Access
' driver, where there is one): two-phase commit, an abort, a database that
' cannot prepare, DAO, a child that writes the same file, a connection that is not enlisted (OLE DB Services -4).
' Microsoft's Jet provider refuses to open inside a transaction of COM+ (VB6 oracle VB-TESTS\DEV-54: E_NOINTERFACE),
' so this test has no output of VB6: its expected output is LinBASIC's, checked by hand.
Private csA As String, csB As String, csC As String, csD As String

Private Sub P(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\..\expected\c_mts54d.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Cnt(ByVal cs As String, ByVal k As String) As String
    On Error GoTo bad
    Dim cn As Object, rs As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open cs
    Set rs = cn.Execute("SELECT COUNT(*) FROM T WHERE K = '" & k & "'")
    Cnt = CStr(rs.Fields(0).Value)
    rs.Close
    cn.Close
    Exit Function
bad:
    Cnt = "err " & Err.Number
End Function

Private Sub Rows(ByVal k As String)
    P "  rows " & k & ": A=" & Cnt(csA, k) & " B=" & Cnt(csB, k) & " C=" & Cnt(csC, k) & " D=" & IIf(csD = "", "-", Cnt(csD, k))
End Sub

' the ODBC data source: the SQLite ODBC driver (Linux), else the Access driver of Windows with D.mdb (win32), else none
Private Function OdbcCs(ByVal d As String) As String
    Dim cn As Object, v As Variant
    On Error Resume Next
    For Each v In Array("Driver={SQLite3 ODBC Driver};Database=" & d & "\D.db", _
                        "Driver={Microsoft Access Driver (*.mdb)};DBQ=" & d & "\D.mdb")
        Err.Clear
        Set cn = CreateObject("ADODB.Connection")
        cn.Open v
        If Err.Number = 0 Then
            cn.Close
            OdbcCs = v
            Exit Function
        End If
    Next
End Function

Private Function Call1(ByVal m As String, ByVal cs As String, ByVal k As String, ByVal how As String) As String
    Dim o As Object
    On Error Resume Next
    Set o = CreateObject("Dtc54.CW")
    Select Case m
    Case "Put": Call1 = o.Put(cs, k, how)
    Case "PutDao": Call1 = o.PutDao(cs, k, how)
    Case "Both": Call1 = o.Both(cs, k, how)
    End Select
    If Err.Number Then Call1 = "err " & Err.Number & " " & Err.Description
    Set o = Nothing
End Function

Sub Main()
    Dim all As String, cn As Object, cs As Variant, d As String
    d = App.Path
    On Error Resume Next
    Kill d & "\..\expected\c_mts54d.txt"
    MkDir d & "\..\expected"
    MkDir d & "\C"
    On Error GoTo 0
    csA = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & d & "\A.mdb"
    csB = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & d & "\B.db"
    csC = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & d & "\C;Extended Properties=dBASE IV;"
    csD = OdbcCs(d)
    For Each cs In Array(csA, csB, csC, csD)
        If cs = "" Then Exit For
        Set cn = CreateObject("ADODB.Connection")
        cn.Open cs
        On Error Resume Next
        cn.Execute "DROP TABLE T"
        On Error GoTo 0
        cn.Execute "CREATE TABLE T (K VARCHAR(20), V INTEGER)"
        cn.Close
    Next
    all = csA & Chr(1) & csB & Chr(1) & csC
    If csD <> "" Then all = all & Chr(1) & csD
    P "== Phase 54: the databases of the runtime in a transaction of COM+"
    P "-- d1: four databases, SetComplete"
    P "  call: " & Call1("Put", all, "d1", "complete")
    Rows "d1"
    P "-- d2: four databases, SetAbort"
    P "  call: " & Call1("Put", all, "d2", "abort")
    Rows "d2"
    P "-- d3: the Jet file cannot prepare (A.mdb.lbtx is a folder with a file), SetComplete"
    MkDir d & "\A.mdb.lbtx"
    Open d & "\A.mdb.lbtx\x.txt" For Output As #1
    Close #1
    P "  call: " & Call1("Put", all, "d3", "complete")
    Kill d & "\A.mdb.lbtx\x.txt"
    RmDir d & "\A.mdb.lbtx"
    Rows "d3"
    P "-- d4: DAO, SetAbort then SetComplete"
    P "  call: " & Call1("PutDao", d & "\A.mdb", "d4", "abort")
    P "  rows d4: A=" & Cnt(csA, "d4")
    P "  call: " & Call1("PutDao", d & "\A.mdb", "d4", "complete")
    P "  rows d4: A=" & Cnt(csA, "d4")
    P "-- d5: the root and a child write the same Jet file, SetAbort then SetComplete"
    P "  call: " & Call1("Both", csA, "d5", "abort")
    P "  rows d5: A=" & Cnt(csA, "d5")
    P "  call: " & Call1("Both", csA, "d5", "complete")
    P "  rows d5: A=" & Cnt(csA, "d5")
    P "-- d6: OLE DB Services=-4 (no enlistment), SetAbort"
    P "  call: " & Call1("Put", csA & ";OLE DB Services=-4", "d6", "abort")
    P "  rows d6: A=" & Cnt(csA, "d6")
    P "-- d7: the same with the SQLite file and the dBASE folder"
    P "  call: " & Call1("Both", csB, "d7", "abort")
    P "  call: " & Call1("Both", csC, "d7", "complete")
    Rows "d7"
    P "== end"
End Sub
