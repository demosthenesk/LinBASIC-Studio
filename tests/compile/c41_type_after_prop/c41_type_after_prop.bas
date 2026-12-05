Attribute VB_Name = "M"
' Phase 20.6 c41 (rd51): a Type after a Property
Private v As Long
Property Get P() As Long
    P = v
End Property
Private Type T
    x As Long
End Type
Sub Main()
End Sub
