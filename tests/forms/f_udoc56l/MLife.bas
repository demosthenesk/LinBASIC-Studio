Attribute VB_Name = "MLife"
Option Explicit
Public gN As Long
Public gMain As Long
Public gObj As CLife
Sub Main()
    gMain = gMain + 1
    L "Main gN=" & gN & " gMain=" & gMain & " gObj=" & (Not gObj Is Nothing)
End Sub
Public Sub Touch(ByVal who As String)
    gN = gN + 1
    L "  " & who & " gN=" & gN & " gMain=" & gMain & " gObj=" & (Not gObj Is Nothing)
    If gObj Is Nothing Then Set gObj = New CLife: gObj.Tag = who
End Sub
Public Function NextStep() As Long
    Dim f As Integer, n As Long
    f = FreeFile
    On Error Resume Next
    Open App.Path & "\step.txt" For Input As #f
    If Err.Number = 0 Then Input #f, n: Close #f
    On Error GoTo 0
    n = n + 1
    f = FreeFile
    Open App.Path & "\step.txt" For Output As #f
    Print #f, n
    Close #f
    NextStep = n
End Function
Public Function PauseMs() As Long
    Dim f As Integer, n As Long
    f = FreeFile
    On Error Resume Next
    Open App.Path & "\pause.txt" For Input As #f
    If Err.Number = 0 Then Input #f, n: Close #f
    PauseMs = n
End Function
Public Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_udoc56l.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
