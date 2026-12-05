Attribute VB_Name = "ModEndIf"
Option Explicit
' Phase 20: EndIf in one word is End If, as VB6 reads a file (VB6 oracle DEV-20/rd24; the DX7 SDK mipmap sample)

Public Sub T_EndIf(fo As Integer)
    Dim x As Long
    x = 3
    if x = 3 then
	Print #fo, "three"
    else
	Print #fo, "other"
    endif
    If x > 1 Then Print #fo, "gt" Else Print #fo, "le"
    If x = 4 Then
        Print #fo, "four"
    EndIf: Print #fo, "after"
    Print #fo, "end"
End Sub
