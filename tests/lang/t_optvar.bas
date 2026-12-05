Attribute VB_Name = "ModOptVar"
Option Explicit
' Phase 20: an Optional Variant with a default is the constant (an Integer 16), not Null (the DX8 SDK ActionMapper)

Private Function OptF(a As Long, Optional b = 16, Optional c = -100, Optional d As Variant = 5) As String
    Dim x As Long
    On Error Resume Next
    x = b
    OptF = TypeName(b) & " " & b & " " & TypeName(c) & " " & c & " " & TypeName(d) & " " & IsMissing(b) & " " & x & " err=" & Err.Number
End Function

Public Sub T_OptVar(fo As Integer)
    Print #fo, OptF(1)
    Print #fo, OptF(1, 3)
    Print #fo, OptF(1, , "s")
End Sub
