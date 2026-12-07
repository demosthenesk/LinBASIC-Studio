Attribute VB_Name = "ModMain"
Option Explicit
Private Type UcsBuf
    n As Long
End Type
Private Type TExch
    ExchGroup As Long
End Type

Private Sub W(u As UcsBuf, ByVal lValue As Long, Optional ByVal Size As Long = 1)
    Log "W " & u.n & " " & lValue & " " & Size
End Sub

Private Function F(a() As Byte, b() As Byte, Optional ByVal NumIter As Long = 1, Optional ByVal OutSize As Long = 0) As Long
    Log "F " & UBound(a) & " " & UBound(b) & " " & NumIter & " " & OutSize
End Function

Private Function S(ByVal c As Object, Index As Variant, Optional RetVal As Variant) As Boolean
    Log "S " & Index & " " & IsMissing(RetVal)
    RetVal = 7
End Function

Private Function Pen() As Long
    Pen = 3
End Function

Private Sub L(ByVal a As Long, ByVal b As Long, ByVal lPenStyle As Long, Optional ByVal DashAnchor As Long = -1, Optional ByVal GapColor As Long = -1)
    Log "L " & a & " " & b & " " & lPenStyle & " " & DashAnchor & " " & GapColor
End Sub

Private Sub Q(b() As Byte)
    Log "Q " & UBound(b) & " " & b(0)
End Sub

Private Function Arr() As Byte()
    Arr = StrConv("xy", vbFromUnicode)
End Function

Private Sub T(ByVal s As String, Optional ByVal AlertCode As Long = -1)
    Log "T " & s & " " & AlertCode
End Sub

Sub Main()
    Dim u As UcsBuf, x As TExch, v As Variant, o As cT, b() As Byte, e As VBA.ErrObject
    u.n = 5: x.ExchGroup = 29
    W u, 12, Size:=2
    With x
        W u, .ExchGroup, Size:=2
    End With
    F Arr(), Arr(), NumIter:=9, OutSize:=4
    Log "F2 " & F(Arr(), Arr(), OutSize:=8)
    Dim c As New Collection
    If Not S(c, IIf(u.n < 0, "a", "b"), RetVal:=v) Then Log "v " & v
    L 1, 2, Pen(), DashAnchor:=6
    L 1, 2, Pen(), GapColor:=8, DashAnchor:=7
    T "x", AlertCode:=u.n
    Set o = New cT
    o.Recv b, 4, Timeout:=100
    o.Recv b, timeout:=5, HostPort:=80
    Err.Number = 0
    On Error Resume Next
    Err.Raise 1234, "src", "desc"
    Set e = o.LastError
    Log "e " & e.Number & " " & e.Description
    On Error GoTo 0
    Q o.Contents
    Q o.ToJ()
    Q o.ToJ
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
