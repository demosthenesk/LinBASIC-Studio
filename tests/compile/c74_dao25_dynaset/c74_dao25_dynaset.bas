Attribute VB_Name = "ModMain"
Sub Main()
    Dim ds As Dynaset, sn As Snapshot, tb As Table, db As Database
    On Error Resume Next
    Log TypeName(ds) & " " & TypeName(sn) & " " & TypeName(tb)
    FreeLocks
    Log "freelocks " & Err.Number
    Set ds = db.CreateDynaset("T")
    Log "createdynaset " & Err.Number
    Log DBEngine.Version
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
