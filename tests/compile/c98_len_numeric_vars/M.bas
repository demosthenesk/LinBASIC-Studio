Attribute VB_Name = "M"
Private Type TPkt
    id As String * 8
    op As Integer
    ver As Long
    ip(3) As Byte
    port As Integer
    nm As String * 18
    d As Double
End Type
Private Type TDyn
    a As Long
    s As String
End Type
Private Type TArr
    a As Long
    b() As Byte
End Type
Private Type TVar
    a As Integer
    v As Variant
End Type
Private Type TObj
    a As Integer
    o As Object
End Type
Private Type TNest
    a As Byte
    p As TPkt
End Type
Private L As Long
Private i As Integer
Private dd As Double
Private y As Byte
Private c As Currency
Private bo As Boolean
Private dt As Date
Private sg As Single

Sub Main()
Open App.Path & "\out.txt" For Output As #1
Dim b1(Len(L)) As Byte, b2(Len(i)) As Byte, b3(Len(dd)) As Byte, b4(Len(y)) As Byte, b5(Len(c)) As Byte, b6(Len(bo)) As Byte, b7(Len(dt)) As Byte, b8(Len(sg)) As Byte
P UBound(b1), UBound(b2), UBound(b3), UBound(b4), UBound(b5), UBound(b6), UBound(b7), UBound(b8)
Close #1
End Sub

Sub P(ParamArray a())
  Dim i As Long, s As String
  For i = 0 To UBound(a): s = s & " " & a(i): Next
  Print #1, Trim$(s)
End Sub
