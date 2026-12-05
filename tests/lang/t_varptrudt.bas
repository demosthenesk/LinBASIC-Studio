Attribute VB_Name = "ModVarPtrUdt"
Option Explicit
' Phase 20.16 (The trick's Direct2D modules): VarPtr(t) + n of a Type with a fixed array in it - a procedure of a
' DLL gets the bytes of VB6's layout there (GetMem8 c, ByVal VarPtr(IID) + 8 of a UUID), and what it writes comes back.

Private Type UUID
    Data1 As Long
    Data2 As Integer
    Data3 As Integer
    Data4(7) As Byte
End Type
Private Type MIXED
    a As Integer
    b(2) As Integer
    c As Long
End Type

Private Declare Function GetMem8 Lib "msvbvm60" (ByRef pSrc As Any, ByRef pDst As Any) As Long
Private Declare Function GetMem4 Lib "msvbvm60" (ByRef pSrc As Any, ByRef pDst As Any) As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (lpDst As Any, lpSrc As Any, ByVal Length As Long)

Private f As Integer

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Private Function IID_IDWriteFactory() As UUID
    GetMem8 543017151384793.4554@, IID_IDWriteFactory
    GetMem8 524995195940339.1138@, ByVal VarPtr(IID_IDWriteFactory) + 8
End Function

Private Function GuidStr(u As UUID) As String
    Dim i As Long, s As String
    s = Hex$(u.Data1) & "-" & Hex$(u.Data2 And &HFFFF&) & "-" & Hex$(u.Data3 And &HFFFF&)
    For i = 0 To 7: s = s & " " & Hex$(u.Data4(i)): Next
    GuidStr = s
End Function

Public Sub T_VarPtrUdt(ff As Integer)
    f = ff
    Dim u As UUID, m As MIXED, v As Long, i As Long
    u = IID_IDWriteFactory()
    P "iid: " & GuidStr(u)
    ' read from VB6's offsets
    GetMem4 ByVal VarPtr(u) + 8, v
    P "at 8: " & Hex$(v)
    GetMem4 ByVal VarPtr(u) + 12, v
    P "at 12: " & Hex$(v)
    ' MIXED: a at 0, b at 2, 4, 6, c at 8 (VB6 layout, 12 bytes)
    m.a = 1: m.b(0) = 2: m.b(1) = 3: m.b(2) = 4: m.c = 5
    GetMem4 ByVal VarPtr(m) + 2, v
    P "b0 b1: " & Hex$(v)
    v = &H7777
    CopyMemory ByVal VarPtr(m) + 6, v, 2
    v = 123456
    CopyMemory ByVal VarPtr(m) + 8, v, 4
    P "m: " & m.a & " " & m.b(0) & " " & m.b(1) & " " & m.b(2) & " " & m.c
    P "len: " & LenB(m) & " " & Len(u)
End Sub
