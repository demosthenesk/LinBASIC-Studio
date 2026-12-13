Attribute VB_Name = "Main"
Option Explicit
' Phase 45 (Error Lookup): the texts of the system's messages (FormatMessage of Windows) for the Win32 errors and
' the HRESULTs of the common facilities, in English (LANGID 0x409), into winmsg.txt next to the program.
Private Declare Function FormatMessage Lib "kernel32" Alias "FormatMessageA" (ByVal dwFlags As Long, ByVal lpSource As Long, _
    ByVal dwMessageId As Long, ByVal dwLanguageId As Long, ByVal lpBuffer As String, ByVal nSize As Long, ByVal Arguments As Long) As Long
Private Const FLAGS As Long = &H1000& Or &H200&      ' FORMAT_MESSAGE_FROM_SYSTEM Or FORMAT_MESSAGE_IGNORE_INSERTS

Private Sub One(ByVal f As Integer, ByVal code As Long)
    Dim b As String, n As Long
    b = String$(2048, 0)
    n = FormatMessage(FLAGS, 0, code, &H409, b, 2048, 0)
    If n > 0 Then
        b = Left$(b, n)
        b = Replace(Replace(Replace(b, vbCr, " "), vbLf, " "), vbTab, " ")
        Do While InStr(b, "  ") > 0: b = Replace(b, "  ", " "): Loop
        Print #f, Hex$(code) & vbTab & Trim$(b)
    End If
End Sub

Sub Main()
    Dim f As Integer, i As Long, fac As Variant
    f = FreeFile
    Open App.Path & "\winmsg.txt" For Output As #f
    For i = 0 To 15999
        One f, i
    Next
    For Each fac In Array(&H8000&, &H8001&, &H8002&, &H8003&, &H8004&, &H8009&, &H800B&, &H8010&, &H8011&, &H8019&)
        For i = 0 To &HFFFF&
            If (i And &HFFF&) = 0 Then DoEvents
            One f, ((fac - &H8000&) * &H10000 + i) Or &H80000000
        Next
    Next
    Close #f
    f = FreeFile
    Open App.Path & "\winmsg.done" For Output As #f
    Print #f, "done"
    Close #f
End Sub
