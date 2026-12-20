Attribute VB_Name = "MLog"
Option Explicit
Public Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Public Function NextStep() As Long
    Dim f As Integer, n As Long
    f = FreeFile
    On Error Resume Next
    Open App.Path & "\step.txt" For Input As #f
    If Err.Number = 0 Then Input #f, n: Close #f
    On Error GoTo 0
    n = n + 1
    f = FreeFile
    Open App.Path & "\step.txt" For Output As #f
    Print #f, n
    Close #f
    NextStep = n
End Function
Public Sub VbdDump(ByVal name As String)
    ' the .vbd as bytes: its length, a sum of them without the CLSID (1104-1119) and the time (1132-1139) of the
    ' root storage, and the 16-byte lines of the sectors after the directory
    Dim f As Integer, b() As Byte, i As Long, sum As Long, s As String
    f = FreeFile
    Open App.Path & "\" & name For Binary Access Read As #f
    ReDim b(0 To LOF(f) - 1)
    Get #f, , b
    Close #f
    For i = 0 To UBound(b)
        If Not ((i >= 1104 And i <= 1119) Or (i >= 1132 And i <= 1139)) Then sum = (sum * 31 + b(i)) Mod 1000003
    Next
    L "  " & name & ": " & (UBound(b) + 1) & " bytes, sum " & sum
    For i = 1536 To UBound(b)
        s = s & Right$("0" & Hex$(b(i)), 2)
        If (i + 1) Mod 16 = 0 Then
            If s <> String$(32, "0") Then L "  " & Hex$(i - 15) & ": " & s
            s = ""
        End If
    Next
End Sub
Public Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_udoc56n.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
