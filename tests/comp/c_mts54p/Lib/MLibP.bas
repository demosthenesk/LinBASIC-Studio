Attribute VB_Name = "MLibP"
Option Explicit
' Phase 54: object pooling - the code the classes share
Private gIds As Long

Public Function NextId() As Long
    gIds = gIds + 1
    NextId = gIds
End Function

Public Sub LogLine(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\log.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
