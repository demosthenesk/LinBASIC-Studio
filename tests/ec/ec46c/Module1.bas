Attribute VB_Name = "Module1"
Option Explicit

Sub Main()
    On Error Resume Next
    Dim x As Long
    x = 1 / 0
    Debug.Print "e"; Err.Number
    Err.Clear
    Debug.Print "after"
    x = 2
    Debug.Print "e2"; Err.Number
    Form1.Show
End Sub
