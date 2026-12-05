Attribute VB_Name = "ModSafeArr"
Option Explicit
' Phase 20.15 (fafalone's Lems64): an array over memory a SAFEARRAY Type describes -
' CopyMemory ByVal VarPtrArray(a()), VarPtr(sa), 4, and 0& to let it go (the idiom for the bits of a DIB).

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
Private Type SAFEARRAY2D
    cDims As Integer
    fFeatures As Integer
    cbElements As Long
    cLocks As Long
    pvData As Long
    Bounds(0 To 1) As SAFEARRAYBOUND
End Type

Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (lpDst As Any, lpSrc As Any, ByVal Length As Long)
Private Declare Function VarPtrArray Lib "msvbvm60" Alias "VarPtr" (Ptr() As Any) As Long

Private f As Integer

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Public Sub T_SafeArr(ff As Integer)
    f = ff
    Dim src(0 To 7) As Byte, i As Long, s As String
    For i = 0 To 7: src(i) = i * 10: Next
    Dim ov() As Byte, sa As SAFEARRAY1D
    With sa
        .cDims = 1
        .cbElements = 1
        .pvData = VarPtr(src(2))
        .Bounds.cElements = 4
        .Bounds.lLbound = 1
    End With
    CopyMemory ByVal VarPtrArray(ov()), VarPtr(sa), 4
    P "bounds: " & LBound(ov) & " " & UBound(ov)
    s = ""
    For i = LBound(ov) To UBound(ov): s = s & ov(i) & " ": Next
    P "over: " & s
    ov(1) = 99: ov(4) = 77
    s = ""
    For i = 0 To 7: s = s & src(i) & " ": Next
    P "src: " & s
    CopyMemory ByVal VarPtrArray(ov()), 0&, 4
    On Error Resume Next
    i = UBound(ov)
    P "after: " & Err.Number
    On Error GoTo 0

    Dim lsrc(0 To 5) As Long, lv() As Long, sb As SAFEARRAY2D
    For i = 0 To 5: lsrc(i) = 100 + i: Next
    With sb
        .cDims = 2
        .cbElements = 4
        .pvData = VarPtr(lsrc(0))
        .Bounds(0).cElements = 2          ' the rightmost dimension: lv(x, 0 To 1)
        .Bounds(0).lLbound = 0
        .Bounds(1).cElements = 3          ' the leftmost: lv(0 To 2, y)
        .Bounds(1).lLbound = 0
    End With
    CopyMemory ByVal VarPtrArray(lv()), VarPtr(sb), 4
    P "2d: " & UBound(lv, 1) & " " & UBound(lv, 2) & " " & lv(0, 0) & " " & lv(1, 0) & " " & lv(2, 0) & " " & lv(0, 1) & " " & lv(2, 1)
    lv(1, 1) = -5
    P "2d src: " & lsrc(4)
    CopyMemory ByVal VarPtrArray(lv()), 0&, 4
End Sub
