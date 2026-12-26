Attribute VB_Name = "MqLog"
Option Explicit
' Phase 67: what every MSMQ test writes (expected\<name>.txt), with the computer's name and GUID masked

Public LogName As String
Public MachName As String
Public MachGuid As String

Public Sub InitLog(ByVal nm As String)
    Dim mqa As New MSMQApplication
    LogName = nm
    On Error Resume Next
    Kill App.Path & "\expected\" & LogName & ".txt"
    MkDir App.Path & "\expected"
    Err.Clear
    MachName = mqa.Machine
    Er "init: Machine"
End Sub

Public Sub WriteLog(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\" & LogName & ".txt" For Append As #f
    Print #f, Mask(s)
    Close #f
End Sub

Public Function Mask(ByVal s As String) As String
    Dim g As String
    g = MachGuid
    If Left$(g, 1) = "{" Then g = Mid$(g, 2, Len(g) - 2)
    If Len(g) > 0 Then s = Replace(s, "{" & g & "}", "{MACHINE}", , , vbTextCompare)
    If Len(g) > 0 Then s = Replace(s, g, "MACHINE-GUID", , , vbTextCompare)
    If Len(MachName) > 0 Then s = Replace(s, MachName, "<M>", , , vbTextCompare)
    Mask = s
End Function

Public Function Hx(v As Variant) As String
    Dim i As Long, s As String
    If IsArray(v) Then
        s = "[" & (UBound(v) - LBound(v) + 1) & "]"
        For i = LBound(v) To UBound(v)
            If i - LBound(v) < 48 Then s = s & " " & Right$("0" & Hex$(v(i)), 2)
        Next
    Else
        s = "(not an array: " & TypeName(v) & ")"
    End If
    Hx = s
End Function

Public Function VS(v As Variant) As String
    On Error Resume Next
    If IsObject(v) Then
        If v Is Nothing Then VS = "Nothing" Else VS = "<" & TypeName(v) & ">"
    ElseIf IsArray(v) Then
        VS = TypeName(v) & Hx(v)
    ElseIf IsNull(v) Then
        VS = "Null"
    ElseIf IsEmpty(v) Then
        VS = "Empty"
    ElseIf VarType(v) = vbDate Then
        If Abs(DateDiff("s", v, Now)) < 600 Then VS = "Date:now" Else VS = "Date:" & Format$(v, "yyyy-mm-dd hh:nn:ss")
    Else
        VS = TypeName(v) & ":" & CStr(v)
    End If
    If Err.Number <> 0 Then VS = "(VS error " & Err.Number & ")": Err.Clear
End Function

Public Sub Er(ByVal what As String)
    If Err.Number <> 0 Then
        WriteLog "  ! " & what & ": " & Err.Number & " (&H" & Hex$(Err.Number) & ") [" & Err.Source & "] " & Replace(Replace(Err.Description, vbCr, "\r"), vbLf, "\n")
        Err.Clear
    End If
End Sub

Public Function GuidMask(ByVal g As String) As String
    g = Replace(g, Chr$(0), "")
    If Len(g) = 36 Then g = "{" & g & "}"
    If g = "{00000000-0000-0000-0000-000000000000}" Then
        GuidMask = "{zero}"
    ElseIf Len(g) = 38 And Left$(g, 1) = "{" Then
        GuidMask = "{guid}"
    Else
        GuidMask = g
    End If
    If Len(g) > 0 And InStr(1, MachGuid, Mid$(g, 2, 36), vbTextCompare) > 0 And Len(g) = 38 Then GuidMask = "{MACHINE}"
End Function

' the 20 bytes of a message id: the computer's GUID and a number - the GUID part checked, the number left out
Public Function IdMask(v As Variant) As String
    Dim i As Long, s As String, b(15) As Byte, g As String
    On Error Resume Next
    If Not IsArray(v) Then IdMask = VS(v): Exit Function
    If UBound(v) - LBound(v) + 1 <> 20 Then IdMask = Hx(v): Exit Function
    s = ""
    For i = 0 To 15: s = s & Right$("0" & Hex$(v(LBound(v) + i)), 2): Next
    If s = String$(32, "0") Then
        g = "zero"
    Else
        g = "{" & Mid$(s, 7, 2) & Mid$(s, 5, 2) & Mid$(s, 3, 2) & Mid$(s, 1, 2) & "-" & Mid$(s, 11, 2) & Mid$(s, 9, 2) & "-" & Mid$(s, 15, 2) & Mid$(s, 13, 2) & "-" & Mid$(s, 17, 4) & "-" & Mid$(s, 21, 12) & "}"
        g = GuidMask(g)
    End If
    s = ""
    For i = 16 To 19: s = s & Right$("0" & Hex$(v(LBound(v) + i)), 2): Next
    If s = "00000000" Then IdMask = "id(" & g & ",0)" Else IdMask = "id(" & g & ",n)"
End Function

Public Sub DelQ(ByVal path As String)
    Dim qi As New MSMQQueueInfo
    On Error Resume Next
    qi.PathName = path
    qi.Delete
    Err.Clear
End Sub
