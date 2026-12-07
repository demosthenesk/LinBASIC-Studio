Attribute VB_Name = "ModMain"
Option Explicit
Public Type Sz
    Width As Single
    Height As Single
End Type
Function Redir(ByVal a As Single) As Sz
    Dim o As Object
    Set o = New C1
    CallByName o, "Measure", VbMethod Or VbGet, a, Redir.Width, Redir.Height
End Function
Function Redir2(ByVal a As Single) As Sz
    Dim o As Object
    Set o = New C1
    Call o.Measure(a, Redir2.Width, Redir2.Height)
End Function
Sub Main()
    Dim s As Sz, x As Single, y As Single, o As Object, r As Long
    s = Redir(5)
    Log s.Width & " " & s.Height
    s = Redir2(6)
    Log s.Width & " " & s.Height
    Set o = New C1
    r = CallByName(o, "Measure", VbMethod, 3, x, y)
    Log r & " " & x & " " & y
    Log CallByName(o, "Twice", VbMethod Or VbGet, 21)
    On Error Resume Next
    r = CallByName(o, "Measure", 12, 1, x, y)
    Log "err " & Err.Number
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
