Attribute VB_Name = "ModLateRefS"
Option Explicit
' A String variable given ByRef to a late-bound call and read in the same expression (P-code; native VB6 reads
' the string it freed there - not a test)
Private ff As Integer

Private Sub W(ByVal s As String)
    Print #ff, s
End Sub

Public Sub T_LateRefS(f As Integer)
    Dim o As Object, s As String
    ff = f
    Set o = New CRefT
    s = "a": W "str " & o.RefS(s) & " " & s
    s = "a": s = o.RefS(s) & s: W "strself " & s
    s = "a": W "strafter " & o.RefS(s) & " " & Len(s) & " " & s
End Sub
