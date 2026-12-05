Attribute VB_Name = "ModAryMove"
Option Explicit
' Phase 20.16 (The trick's SaveImage): MoveArray a(), VarPtr(sa) - msvbvm60's __vbaAryMove makes the array the
' one a SAFEARRAY Type describes (over its memory), and puts 0 in the source pointer.

Private Type SAFEARRAYBOUND
    cElements As Long
    lLbound As Long
End Type
Private Type SAFEARRAY1D
    cDims As Integer
    fFeatures As Integer
    cbElements As Long
    cLocks As Long
    pvData As Long
    Bounds As SAFEARRAYBOUND
End Type

Private Declare Sub MoveArray Lib "msvbvm60" Alias "__vbaAryMove" (Destination() As Any, Source As Any)

Private f As Integer

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Private Sub Over(src() As Byte)
    Dim b() As Byte, sa As SAFEARRAY1D, pp As Long, i As Long, s As String
    sa.cDims = 1
    sa.fFeatures = 1                ' FADF_AUTO: the memory is not the array's
    sa.cbElements = 1
    sa.pvData = VarPtr(src(2))
    sa.Bounds.cElements = 4
    sa.Bounds.lLbound = 1
    pp = VarPtr(sa)
    MoveArray b(), pp
    P "bounds: " & LBound(b) & " " & UBound(b)
    P "source: " & pp
    For i = LBound(b) To UBound(b): s = s & " " & b(i): Next
    P "over:" & s
    For i = LBound(b) To UBound(b)
        b(i) = Not b(i)
    Next
    b(1) = 99
End Sub

Public Sub T_AryMove(ff As Integer)
    f = ff
    Dim src(0 To 7) As Byte, i As Long, s As String
    For i = 0 To 7: src(i) = i * 10: Next
    Over src
    For i = 0 To 7: s = s & " " & src(i): Next
    P "src:" & s
End Sub
