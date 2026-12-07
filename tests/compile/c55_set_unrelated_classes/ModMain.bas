Attribute VB_Name = "ModMain"
Option Explicit
Function Mk() As C1
    Set Mk = New C1
End Function
Sub Main()
    Dim a As C1, b As C2, i As I1, o As Object
    Set a = New C1
    On Error Resume Next
    Set b = a
    Log "b " & Err.Number & " " & (b Is Nothing)
    Err.Clear
    Set i = Mk()
    Log "i " & Err.Number
    Err.Clear
    Set o = New C2
    Set a = o
    Log "a " & Err.Number
    Err.Clear
    Dim c As C2
    Set c = New C2
    Set i = c
    Set c = Nothing
    Set c = i
    Log "c " & Err.Number & " " & TypeName(c)
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
