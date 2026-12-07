Attribute VB_Name = "ModMain"
Option Explicit
Private Declare Function VariantCopyInd Lib "oleaut32" (pvarDest As Variant, pvarSrc As Any) As Long
Private Declare Function VariantCopy Lib "oleaut32" (pvarDest As Variant, pvarSrc As Any) As Long
Function F() As Variant
    Set F = New Collection
End Function
Sub Main()
    Dim a As Variant, b As Variant, r As Long
    b = 5
    r = VariantCopy(a, b)
    Log r & " " & TypeName(a) & " " & a
    b = "abc"
    r = VariantCopy(a, b)
    Log r & " " & TypeName(a) & " " & a
    r = VariantCopyInd(a, F())
    Log r & " " & TypeName(a)
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
