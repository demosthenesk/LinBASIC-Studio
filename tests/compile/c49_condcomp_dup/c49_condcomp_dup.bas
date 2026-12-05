Attribute VB_Name = "ModMain"
Option Explicit
#If Win32 Then
#Const UNICODE = 1
#Else
#Const UNICODE = 0
#End If
Sub Main()
    Log "ran"
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
