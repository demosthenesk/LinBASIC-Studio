Attribute VB_Name = "ModResNext2"
Option Explicit
' Phase 19: On Error Resume Next and an error in the header of For (the limit, the step, the start: VB6 evaluates
' them in that order, then goes into the body once with what it has), in Select Case x (x Empty) and in a Case line
' (into its block). VB6 oracles DEV-19/rd11 - rd13. Every loop stops itself after 5 rounds.

Private o As Object
Private lg As String

Private Function F(nm As String, v As Long) As Long
    lg = lg & " " & nm
    F = v
End Function

Private Function B(nm As String) As Long
    lg = lg & " " & nm & "!"
    B = o.Count
End Function

Public Sub T_ResNext2(fo As Integer)
    Dim n As Long, i As Long, v As Variant, d As Double
    On Error Resume Next
    lg = ""
    For i = F("start", 1) To F("limit", 2) Step F("step", 1)
        lg = lg & " [" & i & "]"
    Next
    Print #fo, "order:" & lg & " after=" & i
    lg = "": i = 7: n = 0
    For i = B("start") To F("limit", 9) Step F("step", 2)
        lg = lg & " [" & i & "]": n = n + 1: If n > 4 Then Exit For
    Next
    Print #fo, "bad start:" & lg & " after=" & i
    lg = "": i = 7: n = 0
    For i = F("start", 1) To B("limit") Step F("step", 2)
        lg = lg & " [" & i & "]": n = n + 1: If n > 4 Then Exit For
    Next
    Print #fo, "bad limit:" & lg & " after=" & i
    lg = "": i = 7: n = 0
    For i = F("start", 1) To F("limit", 9) Step B("step")
        lg = lg & " [" & i & "]": n = n + 1: If n > 4 Then Exit For
    Next
    Print #fo, "bad step:" & lg & " after=" & i
    lg = "": i = -3: n = 0
    For i = F("start", 1) To B("limit") Step F("step", -1)
        lg = lg & " [" & i & "]": n = n + 1: If n > 4 Then Exit For
    Next
    Print #fo, "bad limit neg:" & lg & " after=" & i
    lg = "": i = 0: n = 0
    For i = 0 To o.Count - 1
        n = n + 1: If n > 4 Then Exit For
    Next
    Print #fo, "no step, bad limit: n=" & n & " i=" & i
    lg = "": v = "x": n = 0
    For v = F("start", 1) To B("limit")
        lg = lg & " [" & v & "]": n = n + 1: If n > 4 Then Exit For
    Next
    Print #fo, "variant bad limit:" & lg & " after=" & v & " " & TypeName(v)
    lg = "": d = 9: n = 0
    For d = 0.5 To B("limit")
        lg = lg & " [" & d & "]": n = n + 1: If n > 4 Then Exit For
    Next
    Print #fo, "double bad limit:" & lg & " after=" & d
    Err.Clear
    lg = ""
    Select Case B("sel")
    Case F("c1", 5): lg = lg & " body1"
    Case Empty: lg = lg & " bodyE"
    Case Else: lg = lg & " else"
    End Select
    Print #fo, "select:" & lg & " err=" & Err.Number
    Err.Clear
    lg = ""
    Select Case F("sel", 3)
    Case F("c1", 1), B("c2"), F("c3", 3): lg = lg & " body1"
    Case F("c4", 3): lg = lg & " body2"
    End Select
    Print #fo, "case list:" & lg & " err=" & Err.Number
    Err.Clear
    lg = ""
    Select Case F("sel", 4)
    Case F("lo", 1) To B("hi"): lg = lg & " range"
    Case Is > F("is", 3): lg = lg & " is"
    End Select
    Print #fo, "case range:" & lg & " err=" & Err.Number
    Err.Clear: n = 0
    Select Case o.Count
    Case 0: n = 1
    Case 1 To 5: n = 2
    End Select
    Print #fo, "select no else: n=" & n & " err=" & Err.Number
    Err.Clear: n = 0
    Select Case o.Count
    Case True: n = 1
    Case Else: n = 2
    End Select
    Print #fo, "select else: n=" & n
    Print #fo, "end"
End Sub
