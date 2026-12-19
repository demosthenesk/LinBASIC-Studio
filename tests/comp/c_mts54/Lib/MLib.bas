Attribute VB_Name = "MLib"
Option Explicit
' Phase 54 oracle: transactions on two databases, roles, object pooling - the code the classes share

Public Sub LogLine(ByVal s As String)
    Dim f As Integer, n As Integer, t As Single
    On Error GoTo busy
again:
    f = FreeFile
    Open App.Path & "\log.txt" For Append As #f
    Print #f, s
    Close #f
    Exit Sub
busy:
    n = n + 1
    If n > 200 Then Exit Sub
    t = Timer
    Do While Timer - t < 0.02 And Timer >= t
    Loop
    Resume again
End Sub

' a number for each object of the process (the Shared Property Manager: the same in every thread of a server)
Public Function NextId(ByVal grp As String) As Long
    Dim m As SharedPropertyGroupManager, g As SharedPropertyGroup, p As SharedProperty
    Dim ex1 As Boolean, ex2 As Boolean
    Set m = New SharedPropertyGroupManager
    Set g = m.CreatePropertyGroup("G54", LockSetGet, Process, ex1)
    Set p = g.CreateProperty(grp, ex2)
    p.Value = p.Value + 1
    NextId = p.Value
End Function

Public Function TxDesc() As String
    Dim c As ObjectContext
    Set c = GetObjectContext()
    If c Is Nothing Then
        TxDesc = "ctx=Nothing"
    Else
        TxDesc = "tx=" & c.IsInTransaction
    End If
End Function

' a row of K in the table T of a database
Public Sub PutRow(ByVal cs As String, ByVal k As String)
    Dim cn As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open cs
    cn.Execute "INSERT INTO T (K, V) VALUES ('" & k & "', 1)"
    cn.Close
End Sub

' the vote of an object (how: complete, abort, disable, enable, none, raise, raiseonly)
Public Sub Vote(ByVal how As String, ByVal src As String)
    Select Case how
    Case "complete": GetObjectContext.SetComplete
    Case "abort": GetObjectContext.SetAbort
    Case "disable": GetObjectContext.DisableCommit
    Case "enable": GetObjectContext.EnableCommit
    Case "raise"
        GetObjectContext.SetAbort
        Err.Raise vbObjectError + 54, src, "the work failed"
    Case "raiseonly"
        Err.Raise vbObjectError + 55, src, "an error without a vote"
    End Select
End Sub

Public Function ErrText() As String
    ErrText = "err " & Err.Number & " " & Err.Description
End Function
