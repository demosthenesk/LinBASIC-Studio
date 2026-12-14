Attribute VB_Name = "Module1"
Option Explicit
Type TP
    a As Long
    b As String
End Type

Sub Main()
    Dim k As Long, t As TP, r As String, c As Class1
    Set c = New Class1
    For k = 1 To 4
        r = Fmt(k)
        Debug.Print r
    Next
    With t
        .a = 5
        .b = "x"
        Debug.Print .a; .b
    End With
    Debug.Print c.Twice(21)
    Debug.Print "end"; k
End Sub

Function Fmt(ByVal v As Long) As String
    Dim s As String
    s = "v" & v
    Fmt = s
End Function
