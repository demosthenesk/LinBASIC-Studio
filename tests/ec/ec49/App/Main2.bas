Attribute VB_Name = "Main2"
Sub Main()
    Dim o As Object
    Set o = CreateObject("Lib.Class1")
    o.Work 7
    o.Other 5
    Debug.Print "end"
End Sub
