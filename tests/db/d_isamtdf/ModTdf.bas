Attribute VB_Name = "ModTdf"
Option Explicit
' Phase 28 oracle i15 (VB-TESTS/DEV-28): DAO 3.6 - is a table made by Execute "CREATE TABLE" in the TableDefs without Refresh
' (.mdb and the ISAMs), after the collection was read once; and after DROP TABLE.
Private f As Integer

Private Sub L(ByVal db As DAO.Database, ByVal t As String)
    Dim td As DAO.TableDef, s As String
    For Each td In db.TableDefs
        If (td.Attributes And dbSystemObject) = 0 Then s = s & " " & td.Name
    Next
    Print #f, "  " & t & ":" & s & " (" & db.TableDefs.Count & ")"
End Sub

Private Sub One(ByVal title As String, ByVal path As String, ByVal cn As String, ByVal tn As String)
    Dim db As DAO.Database
    On Error GoTo bad
    Print #f, "== " & title
    If cn = "" Then
        Set db = DBEngine.CreateDatabase(path, dbLangGeneral)
    Else
        Set db = DBEngine.OpenDatabase(path, False, False, cn)
    End If
    L db, "open"
    db.Execute "CREATE TABLE " & tn & " (ID LONG, Name TEXT(20))"
    L db, "after CREATE"
    db.Execute "CREATE TABLE " & Replace(tn, "People", "Other") & " (ID LONG)"
    L db, "after CREATE 2"
    db.TableDefs.Refresh
    L db, "Refresh"
    db.Execute "DROP TABLE " & Replace(tn, "People", "Other")
    L db, "after DROP"
    db.TableDefs.Refresh
    L db, "Refresh"
    db.Close
    Exit Sub
bad:
    Print #f, "  ! " & Err.Number & " " & Err.Description
End Sub

Private Sub Fresh(ByVal d As String)
    On Error Resume Next
    MkDir d
    Kill d & "\*.*"
    Err.Clear
End Sub

Sub Main()
    Dim o As String
    f = FreeFile
    Open App.Path & "\expected\d_isamtdf.txt" For Output As #f
    o = App.Path & "\out"
    Fresh o
    Fresh o & "\dbf": Fresh o & "\pdx": Fresh o & "\txt"
    One "Access", o & "\a.mdb", "", "People"
    One "dBASE IV", o & "\dbf", "dBASE IV;", "People"
    One "Paradox 5.x", o & "\pdx", "Paradox 5.x;", "People"
    One "Excel 8.0", o & "\b.xls", "Excel 8.0;", "People"
    One "Text", o & "\txt", "Text;", "People#txt"
    Print #f, "== end"
    Close #f
End Sub
