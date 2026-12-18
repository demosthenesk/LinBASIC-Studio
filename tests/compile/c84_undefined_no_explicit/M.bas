Attribute VB_Name = "M"
Sub Main()
    x = 1
    If x = 2 Then y = Foo(x, z) + "a"
    Open App.Path & "\out.txt" For Output As #1: Print #1, "ran": Close #1
End Sub
