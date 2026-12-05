Attribute VB_Name = "M"
' Phase 20.6 c43_var_hides_sub (rd58): a local variable named as a Sub, calling the Sub
Sub L(t As String)
    Open App.Path & "\out.txt" For Append As #1: Print #1, t: Close #1
End Sub
Sub Main()
    Dim l As Long
    l = 5
    L "x" & l
End Sub
