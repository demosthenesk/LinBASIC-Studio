Attribute VB_Name = "MCli"
Option Explicit
' Phase 54 oracle: object pooling - the client of Mts54P.CPool (JIT, pool 2..3, 1500 ms; no
' calls) and Mts54P.CPoolN (no JIT, pool 0..2, 1000 ms); the objects go back to the pool by SetComplete only: a
' release reaches COM+ when .NET collects the proxy (gc.Collect), and the program ends with CPoolN's objects in use
Private ph As String
Private gc As Object

Private Sub P(ByVal s As String)
    LogLine s
End Sub

Private Function E() As String
    E = "err " & Err.Number & " " & Err.Description
End Function

Private Sub Q(ByVal label As String, ByVal r As String)
    If Err.Number Then P "  " & label & ": " & E() Else P "  " & label & ": " & r
    Err.Clear
End Sub

Private Function Make(ByVal progid As String, ByVal label As String) As Object
    Dim t As Single, o As Object
    On Error Resume Next
    t = Timer
    Set o = CreateObject(progid)
    If Err.Number Then
        P "  " & label & ": " & E() & IIf(Timer - t > 0.8, " (waited)", "")
        Err.Clear
    Else
        P "  " & label & ": made"
    End If
    Set Make = o
End Function

Sub Main()
    Dim pp(1 To 4) As Object, i As Integer, r As String
    ph = Command$
    On Error Resume Next
    Kill App.Path & "\log.txt"
    Err.Clear
    P "== Phase 54 pooling " & ph
    Set gc = CreateObject("Mts54P.CGc")
    If ph = "N" Then GoTo poolN
    P "-- CPool (Just-In-Time activation, pool 2 to 3, 1500 ms)"
    For i = 1 To 4
        Set pp(i) = Make("Mts54P.CPool", "new " & i)
        If Not pp(i) Is Nothing Then r = pp(i).Hit(False): Q "p" & i & " Hit(False)", r
    Next
    r = pp(2).Hit(True): Q "p2 Hit(True)", r
    Set pp(4) = Make("Mts54P.CPool", "new 4")
    r = pp(4).Hit(False): Q "p4 Hit(False)", r
    r = pp(2).Hit(False): Q "p2 Hit(False)", r
    r = pp(1).Hit(True): Q "p1 Hit(True)", r
    r = pp(3).Hit(True): Q "p3 Hit(True)", r
    r = pp(4).Hit(True): Q "p4 Hit(True)", r
    r = pp(2).Hit(False): Q "p2 Hit(False)", r
    r = pp(1).Hit(False): Q "p1 Hit(False)", r
    r = pp(2).Hit(True): Q "p2 Hit(True)", r
    r = pp(1).Hit(True): Q "p1 Hit(True)", r
    For i = 1 To 4
        Set pp(i) = Nothing
    Next
    gc.Collect
    P "  all released"
    Set pp(1) = Make("Mts54P.CPool", "new again")
    r = pp(1).Hit(True): Q "Hit(True)", r
    Set pp(2) = Make("Mts54P.CPool", "new again 2")
    r = pp(2).Hit(False): Q "Hit(False)", r
    r = pp(1).Hit(False): Q "Hit(False)", r
    r = pp(1).Hit(True): Q "Hit(True)", r
    r = pp(2).Hit(True): Q "Hit(True)", r
    Set pp(1) = Nothing
    Set pp(2) = Nothing
    gc.Collect
    P "  released"

    If ph = "J" Then GoTo done
poolN:
    P "-- CPoolN (no Just-In-Time activation, pool 0 to 2, 1000 ms)"
    For i = 1 To 3
        Set pp(i) = Make("Mts54P.CPoolN", "new " & i)
        If Not pp(i) Is Nothing Then r = pp(i).Hit(False): Q "p" & i & " Hit(False)", r
    Next
    r = pp(2).Hit(False): Q "p2 Hit(False)", r
    r = pp(1).Hit(False): Q "p1 Hit(False)", r
done:
    P "== end"
    Normalize
End Sub

Private Sub LogLine(ByVal s As String)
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

Private Sub Normalize()
    ' (the log as it is: a description of COM has a line feed alone in it)
    Dim f As Integer, all As String
    f = FreeFile
    Open App.Path & "\log.txt" For Binary Access Read As #f
    all = Space$(LOF(f))
    Get #f, , all
    Close #f
    If Dir(App.Path & "\..\expected", vbDirectory) = "" Then MkDir App.Path & "\..\expected"
    f = FreeFile
    Open App.Path & "\..\expected\c_mts54p" & ph & ".txt" For Output As #f
    Print #f, all;
    Close #f
End Sub
