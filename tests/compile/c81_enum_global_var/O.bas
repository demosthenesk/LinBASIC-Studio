Attribute VB_Name = "O"
Public myMode As Long
Public Sub W(ByVal s As String)
    Dim f As Integer: f = FreeFile
    Open App.Path & "\out.txt" For Append As f
    Print #f, s
    Close f
End Sub
