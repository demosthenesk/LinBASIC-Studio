Attribute VB_Name = "ModMain"
Sub Main()
    Dim db As Database, rs As Recordset
    On Error Resume Next
    Set rs = db.CreateDynaset("T")
    Log "ran"
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
