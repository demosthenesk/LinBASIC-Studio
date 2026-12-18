Attribute VB_Name = "M"
Private Enum myMode
    ma = 3
    mb = 8
End Enum
Private myMode As Long
Sub Main()
    W "a " & myMode.ma
    myMode = 7
    W "b " & myMode & " " & myMode.mb
    Select Case 3
        Case Is = myMode.ma: W "c case ma"
        Case Else: W "c else"
    End Select
    Dim z As myMode
    z = myMode.mb
    W "d " & z & " " & TypeName(myMode)
End Sub
Public Sub W(ByVal s As String)
    Dim f As Integer: f = FreeFile
    Open App.Path & "\out.txt" For Append As f
    Print #f, s
    Close f
End Sub
