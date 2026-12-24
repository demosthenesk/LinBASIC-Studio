Attribute VB_Name = "Module1"
Option Explicit
' a module with no indenting
Private Const MAXN As Long = 10
Public Sub Main()
    Dim i As Long, s As String
    Dim c As Class1
    Set c = New Class1
    For i = 1 To MAXN
        If i Mod 2 = 0 Then
            s = s & "even " & _
                CStr(i)
        ElseIf i = 5 Then
            s = s & "five"
        Else
            Select Case i
            Case 1
                s = s & "one"    ' end of line comment
            Case Else
                s = s & "odd"
            End Select
        End If
    Next i
    With c
        .Name = s
    End With
    Debug.Print c.Describe
End Sub
Public Function Total(ByVal n As Long) As Long
    Dim k As Long
    On Error GoTo Fail
    Do While k < n
        k = k + 1
        Total = Total + k
    Loop
    Exit Function
Fail:
    Total = -1
End Function
