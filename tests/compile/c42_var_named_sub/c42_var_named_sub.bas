Attribute VB_Name = "M"
' Phase 20.6 c42_var_named_sub (rd57): a local variable named as a Sub, not calling it
Sub L(t As String)
    Open App.Path & "\out.txt" For Append As #1: Print #1, t: Close #1
End Sub
Sub P()
    Dim l As Long
    l = 5
End Sub
Sub Main()
    P
    L "ok"
End Sub
