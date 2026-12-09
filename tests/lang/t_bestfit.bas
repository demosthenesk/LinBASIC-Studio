Attribute VB_Name = "ModBestFit"
Option Explicit
' What Print # and StrConv write for characters the code page does not have: Windows' best fit (Phase 28,
' VB6 oracle VB-TESTS/DEV-28 i12)

Public Sub T_BestFit(f As Integer)
    Dim v As Variant, b() As Byte, s As String, i As Integer
    For Each v In Array(&H2591, &H2592, &H2593, &H2502, &H2524, &H2561, &H2562, &H2556, &H2555, &H2563, &H2551, &H2557, &H255D, &H255C, &H255B, &H2510, &H2514, &H2534, &H252C, &H251C, &H2500, &H253C, &H255E, &H255F, &H255A, &H2554, &H2569, &H2566, &H2560, &H2550, &H256C, &H2567, &H2568, &H2564, &H2565, &H2559, &H2558, &H2552, &H2553, &H256B, &H256A, &H2518, &H250C, &H2588, &H2584, &H258C, &H2590, &H2580, &H2265, &H2264, &HF7, &H2248, &H2219, &H221A, &H207F, &H25A0, &H2122, &H20AC, &H2026, &H201C, &H3B2, &HFF21, &H263A, &H2190, &H2192, &H221E)
        b = StrConv(ChrW(v), vbFromUnicode)
        s = ""
        For i = 0 To UBound(b): s = s & " " & Hex$(b(i)): Next
        Print #f, Hex$(v); ":"; s; " "; ChrW(v)
    Next
End Sub
