Attribute VB_Name = "modIniFiles"
' Reads and writes the keys of an .ini file ([Section] and Key=Value lines) with the file statements of Basic, on
' every system.
'   s = IniRead(App.Path & "/settings.ini", "Window", "Left", "0")
'   IniWrite App.Path & "/settings.ini", "Window", "Left", CStr(Me.Left)

Public Function IniRead(ByVal file As String, ByVal section As String, ByVal key As String, _
                        Optional ByVal dflt As String = "") As String
    Dim f As Integer, ln As String, inSection As Boolean, p As Long
    IniRead = dflt
    If Dir$(file) = "" Then Exit Function
    f = FreeFile
    Open file For Input As #f
    Do While Not EOF(f)
        Line Input #f, ln
        ln = Trim$(ln)
        If Left$(ln, 1) = "[" Then
            inSection = (StrComp(ln, "[" & section & "]", vbTextCompare) = 0)
        ElseIf inSection Then
            p = InStr(ln, "=")
            If p > 0 Then
                If StrComp(Trim$(Left$(ln, p - 1)), key, vbTextCompare) = 0 Then
                    IniRead = Trim$(Mid$(ln, p + 1))
                    Exit Do
                End If
            End If
        End If
    Loop
    Close #f
End Function

Public Sub IniWrite(ByVal file As String, ByVal section As String, ByVal key As String, ByVal value As String)
    Dim f As Integer, ln As String, lines() As String, n As Long, i As Long
    Dim inSection As Boolean, sectionAt As Long, keyAt As Long, p As Long
    sectionAt = -1: keyAt = -1
    ReDim lines(0)
    If Dir$(file) <> "" Then
        f = FreeFile
        Open file For Input As #f
        Do While Not EOF(f)
            Line Input #f, ln
            ReDim Preserve lines(n)
            lines(n) = ln
            If Left$(Trim$(ln), 1) = "[" Then
                inSection = (StrComp(Trim$(ln), "[" & section & "]", vbTextCompare) = 0)
                If inSection Then sectionAt = n
            ElseIf inSection And keyAt < 0 Then
                p = InStr(ln, "=")
                If p > 0 Then
                    If StrComp(Trim$(Left$(ln, p - 1)), key, vbTextCompare) = 0 Then keyAt = n
                End If
            End If
            n = n + 1
        Loop
        Close #f
    End If
    f = FreeFile
    Open file For Output As #f
    For i = 0 To n - 1
        If i = keyAt Then
            Print #f, key & "=" & value
        Else
            Print #f, lines(i)
        End If
        If i = sectionAt And keyAt < 0 Then Print #f, key & "=" & value
    Next
    If sectionAt < 0 Then
        Print #f, "[" & section & "]"
        Print #f, key & "=" & value
    End If
    Close #f
End Sub
