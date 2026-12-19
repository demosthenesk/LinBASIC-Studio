Attribute VB_Name = "MDtc"
Option Explicit
' Phase 54 (LinBASIC Studio): the code of Dtc54's classes

Public Sub PutRow(ByVal cs As String, ByVal k As String)
    Dim cn As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open cs
    cn.Execute "INSERT INTO T (K, V) VALUES ('" & k & "', 1)"
    cn.Close
End Sub

Public Sub Vote(ByVal how As String)
    If how = "complete" Then GetObjectContext.SetComplete Else GetObjectContext.SetAbort
End Sub
