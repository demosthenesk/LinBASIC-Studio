Attribute VB_Name = "ModMain"
Option Explicit
Private Declare Function GetCurrentThreadId Lib "kernel32" () As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
Sub Main()
    Dim o As Object, t As Long
    t = App.ThreadID
    Log "same " & (t = GetCurrentThreadId())
    Log "nonzero " & (t <> 0) & " " & (t <> 1)
    Set o = App
    Log "late " & (o.ThreadID = t)
    Log "type " & TypeName(App.ThreadID)
    Log "done"
End Sub
