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
Private pk As TPkt

Sub Main()
Open App.Path & "\out.txt" For Output As #1
Dim b(Len(pk.nm)) As Byte
Dim c(Len(pk.op)) As Byte
Dim e(Len(pk.d)) As Byte
P UBound(b), UBound(c), UBound(e)
Close #1
End Sub

Sub P(ParamArray a())
  Dim i As Long, s As String
  For i = 0 To UBound(a): s = s & " " & a(i): Next
  Print #1, Trim$(s)
End Sub
