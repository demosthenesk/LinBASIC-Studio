Attribute VB_Name = "ModLog"
Option Explicit
Private gF As Integer
Public gCancel As Boolean
Public gPath As String

Public Sub L(ByVal s As String)
    If gF = 0 Then gF = FreeFile: Open App.Path & "\expected\f_uc31.txt" For Output As #gF
    Print #gF, s
End Sub

Public Sub LogClose()
    If gF Then Close #gF: gF = 0
End Sub

' the folder of the program in a string: <app> (the same text on every system)
Public Function Mask(ByVal s As String) As String
    If gPath <> "" Then Mask = Replace(s, gPath, "<app>") Else Mask = s
End Function

' a connect string up to its database (what the driver adds after it differs)
Public Function Cut(ByVal s As String) As String
    Dim i As Long
    i = InStr(s, ".db")
    If i Then Cut = Left(s, i + 2) Else Cut = s
End Function

' Err, then the rdoErrors of the engine
Public Sub Chk(ByVal what As String)
    Dim e As rdoError
    If Err.Number = 0 Then rdoEngine.rdoErrors.Clear: Exit Sub
    L "  " & what & " ! " & Err.Number & " [" & Err.Source & "] " & Mask(Err.Description)
    Err.Clear
    For Each e In rdoEngine.rdoErrors
        L "    rdoError " & e.Number & " state=" & e.SQLState & " [" & e.Source & "] " & Mask(e.Description)
    Next
    rdoEngine.rdoErrors.Clear
End Sub
