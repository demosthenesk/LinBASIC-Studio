Attribute VB_Name = "M"
Private Enum myMode
    ma = 3
    mb = 8
    mc
End Enum
Private myMode As Long
Sub Main()
    W "x " & myMode
End Sub
Public Sub W(ByVal s As String)
    Dim f As Integer: f = FreeFile
    Open App.Path & "\out.txt" For Append As f
    Print #f, s
    Close f
End Sub
