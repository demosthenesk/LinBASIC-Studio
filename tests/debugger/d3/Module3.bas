Attribute VB_Name = "Module3"
Option Explicit
' a program run with the debugger that uses a component (Lib3): the component's code runs as compiled code
' (its hooks idle: Step Into does not go into it, its break points are not there), as in VB6

Sub Main()
    Dim o As Object, r As Long
    Set o = CreateObject("Lib3.CLib")
    r = o.Twice(21)
    Debug.Print r
End Sub
