Attribute VB_Name = "ModStdByVal"
Option Explicit
' Phase 20.15 (fafalone's Lems64, its ucProgress): ByVal oFont.Name to As Any - VB6 binds the properties of StdFont
' and StdPicture early (stdole), so the String goes (ANSI, as any ByVal String), not the 16 bytes of a Variant
' ("Bad DLL calling convention", error 49, as for a Variant variable).

Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (lpDst As Any, lpSrc As Any, ByVal Length As Long)

Private f As Integer
Private mFont As StdFont

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Private Function Hexes(b() As Byte, ByVal n As Long) As String
    Dim i As Long, s As String
    For i = 1 To n
        s = s & Right$("0" & Hex$(b(i)), 2) & " "
    Next
    Hexes = RTrim$(s)
End Function

Private Sub FromParam(oFont As StdFont)
    Dim b(1 To 16) As Byte
    CopyMemory b(1), ByVal oFont.Name, Len(oFont.Name) + 1
    P "param: " & Hexes(b, Len(oFont.Name) + 2)
End Sub

Private Sub FromByVal(ByVal oFont As StdFont)
    Dim b(1 To 16) As Byte
    CopyMemory b(1), ByVal (oFont.Name), 3
    P "byval param, (Name): " & Hexes(b, 4)
End Sub

Public Sub T_StdByVal(ff As Integer)
    f = ff
    Dim fo As New StdFont
    fo.Name = "Arial"
    FromParam fo
    FromByVal fo

    Dim b(1 To 16) As Byte
    Set mFont = fo                              ' a module-level variable As StdFont
    CopyMemory b(1), ByVal mFont.Name, 5
    P "module var: " & Hexes(b, 6)

    Dim g As stdole.StdFont                     ' As stdole.StdFont
    Set g = fo
    Erase b
    CopyMemory b(1), ByVal g.Name, 2
    P "stdole.StdFont: " & Hexes(b, 3)

    Dim v As Variant                            ' a Variant stays 16 bytes: error 49
    v = "Arial"
    On Error Resume Next
    CopyMemory b(1), ByVal v, 2
    P "variant: " & Err.Number
    On Error GoTo 0
End Sub
