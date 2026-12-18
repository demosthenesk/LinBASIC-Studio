Attribute VB_Name = "M"
Private Enum myMode
    ma = 3
    mb = 8
    mc
End Enum
Private myMode As Long
Sub Main()
    Dim i As Integer, z As myMode
    For i = 0 To 9
        Select Case i
            Case Is = myMode.ma: W i & " ma"
            Case Is = myMode.mb: W i & " mb"
            Case Is = myMode.mc: W i & " mc"
            Case Is > 4: W i & " >4"
        End Select
    Next
    z = myMode.mc
    W "z " & z & " " & TypeName(z) & " " & (myMode.ma + myMode.mb)
End Sub
Public Sub W(ByVal s As String)
    Dim f As Integer: f = FreeFile
    Open App.Path & "\out.txt" For Append As f
    Print #f, s
    Close f
End Sub
