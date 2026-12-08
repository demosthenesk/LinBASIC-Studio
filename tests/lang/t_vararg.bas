Attribute VB_Name = "ModVararg"
Option Explicit
' Issue #11: variadic C procedures (wsprintf, sprintf, vsprintf) with ByVal / ByRef ParamArray Args() As Any.
' VB6 has no such thing: the expected output is that of the real wsprintf / sprintf of Windows (Windows 7 32-bit and
' 64-bit), for the same arguments.
Private Declare Function wsprintf CDecl Lib "user32" Alias "wsprintfA" (ByVal lpOut As String, ByVal lpFmt As String, _
    ByVal ParamArray Args() As Any) As Long
Private Declare Function wsprintfW CDecl Lib "user32" (ByVal lpOut As Long, ByVal lpFmt As Long, _
    ByVal ParamArray Args As Any()) As Long
' the same procedure with a fixed number of arguments (what worked before)
Private Declare Function wsprintf2 CDecl Lib "user32" Alias "wsprintfA" (ByVal lpOut As String, ByVal lpFmt As String, _
    ByVal a As Long, ByVal b As String) As Long
Private Declare Function sprintfW CDecl Lib "msvcrt" Alias "sprintf" (ByVal buf As String, ByVal fmt As String, _
    ByVal ParamArray Args() As Any) As Long
Private Declare Function vsprintfW CDecl Lib "msvcrt" Alias "vsprintf" (ByVal buf As String, ByVal fmt As String, _
    ByRef ParamArray Args() As Any) As Long
Private Declare Function sprintfL CDecl Lib "libc.so.6" Alias "sprintf" (ByVal buf As String, ByVal fmt As String, _
    ByVal ParamArray Args() As Any) As Long
Private Declare Function vsprintfL CDecl Lib "libc.so.6" Alias "vsprintf" (ByVal buf As String, ByVal fmt As String, _
    ByRef ParamArray Args() As Any) As Long

Private Function Win() As Boolean
    Win = Environ$("OS") = "Windows_NT"
End Function

Private Function Spr(ByVal fmt As String, ParamArray v() As Variant) As String
    ' (a VB procedure with ParamArray: each Variant goes on as what it holds)
    Dim b As String, n As Long
    b = String$(512, 0)
    Select Case UBound(v)
    Case -1: If Win() Then n = sprintfW(b, fmt) Else n = sprintfL(b, fmt)
    Case 0: If Win() Then n = sprintfW(b, fmt, v(0)) Else n = sprintfL(b, fmt, v(0))
    Case 1: If Win() Then n = sprintfW(b, fmt, v(0), v(1)) Else n = sprintfL(b, fmt, v(0), v(1))
    Case 2: If Win() Then n = sprintfW(b, fmt, v(0), v(1), v(2)) Else n = sprintfL(b, fmt, v(0), v(1), v(2))
    End Select
    Spr = n & ":" & Left$(b, n)
End Function

Public Sub T_Vararg(f As Integer)
    Dim b As String, n As Long, i As Integer, s As String, w As String, bt As Byte, v As Variant
    Dim sg As Single, d As Double, c As Currency, ll As Variant
    b = String$(1024, 0)
    ' 0 to 10 arguments: the registers, then the stack (more than 4 on 64-bit Windows, more than 6 on Linux)
    n = wsprintf(b, "plain")
    Print #f, "a0 "; n; Left$(b, n)
    n = wsprintf(b, "%d", 1)
    Print #f, "a1 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d", 1, 2)
    Print #f, "a2 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d", 1, 2, 3)
    Print #f, "a3 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d %d", 1, 2, 3, 4)
    Print #f, "a4 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d %d %d", 1, 2, 3, 4, 5)
    Print #f, "a5 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d %d %d %d", 1, 2, 3, 4, 5, 6)
    Print #f, "a6 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d %d %d %d %d", 1, 2, 3, 4, 5, 6, 7)
    Print #f, "a7 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d %d %d %d %d %d", 1, 2, 3, 4, 5, 6, 7, 8)
    Print #f, "a8 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d %d %d %d %d %d %d", 1, 2, 3, 4, 5, 6, 7, 8, 9)
    Print #f, "a9 "; n; Left$(b, n)
    n = wsprintf(b, "%d %d %d %d %d %d %d %d %d %s", 1, 2, 3, 4, 5, 6, 7, 8, 9, "ten")
    Print #f, "a10 "; n; Left$(b, n)
    ' the types: Integer, Long, Byte, Boolean, String, a Variant; the flags, widths, precisions of wsprintf
    i = -12: bt = 200: s = "text"
    n = wsprintf(b, "[%5d][%-5d][%05d][%x][%X][%#x][%u][%c][%%][%.3s][%ld][%lu][%hd][%s]", i, 42&, 7, 255, 255, 255, -1&, 65, s, 123456, &HB2D05E00, 70000, "end")
    Print #f, "t1 "; n; Left$(b, n)
    n = wsprintf(b, "%d|%d|%d|%i|%s|%5.2s|%-6s|", bt, True, False, i, s & "!", "abc", "ab")
    Print #f, "t2 "; n; Left$(b, n)
    v = 31: ll = "var"
    n = wsprintf(b, "%d %s %d", v, ll, CInt(v) * 2)
    Print #f, "t3 "; n; Left$(b, n)
    w = "Wide text"
    n = wsprintf(b, "%S|%ls|%hs", StrPtr(w), StrPtr("ab"), "cd")
    Print #f, "t4 "; n; Left$(b, n)
    n = wsprintf(b, "%s|%c%c", vbNullString, 0, 66)
    Print #f, "t5 "; n; Left$(b, n)
    ' a fixed Declare of the same procedure
    n = wsprintf2(b, "%d=%s", 5, "five")
    Print #f, "f1 "; n; Left$(b, n)
    ' wsprintfW: its strings in Unicode (StrPtr, and a String of "..." as itself)
    s = String$(64, 0)
    n = wsprintfW(StrPtr(s), StrPtr("%s-%d-%c-%ls"), "Unicode " & ChrW$(&H3A9), 77, &H3A9, "wide")
    Print #f, "w1 "; n; AscW(Mid$(s, 9, 1)); Left$(s, n) = "Unicode " & ChrW$(&H3A9) & "-77-" & ChrW$(&H3A9) & "-wide"
    ' sprintf of the C library: Double, Single (as double), Currency / LongLong (8 bytes), more doubles than registers
    sg = 1.5: d = -2.25: c = 12345.6789@
    b = String$(512, 0)
    If Win() Then
        n = sprintfW(b, "%.3f %.3f %d %8.2f|%I64d", sg, d, 7, 3.14159, c)
    Else
        n = sprintfL(b, "%.3f %.3f %d %8.2f|%lld", sg, d, 7, 3.14159, c)
    End If
    Print #f, "d1 "; n; Left$(b, n)
    If Win() Then
        n = sprintfW(b, "%.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %d %s", 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 9.5, 10.5, 11, "x")
    Else
        n = sprintfL(b, "%.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %d %s", 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 9.5, 10.5, 11, "x")
    End If
    Print #f, "d2 "; n; Left$(b, n)
    If Win() Then
        n = sprintfW(b, "%d %.2f %d %.2f %d %.2f %d %.2f %d", 1, 0.25, 2, 0.5, 3, 0.75, 4, 1.25, 5)
    Else
        n = sprintfL(b, "%d %.2f %d %.2f %d %.2f %d %.2f %d", 1, 0.25, 2, 0.5, 3, 0.75, 4, 1.25, 5)
    End If
    Print #f, "d3 "; n; Left$(b, n)
    Print #f, "d4 "; Spr("%s=%.4f", "pi", 3.14159265); " "; Spr("%d%%", 50); " "; Spr("none")
    ' ByRef ParamArray: the arguments as a va_list (vsprintf)
    If Win() Then
        n = vsprintfW(b, "%d-%s-%.2f-%d", 9, "nine", 9.5, -9)
    Else
        n = vsprintfL(b, "%d-%s-%.2f-%d", 9, "nine", 9.5, -9)
    End If
    Print #f, "v1 "; n; Left$(b, n)
    If Win() Then
        n = vsprintfW(b, "%.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %d %d %d %d %d", 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 9.5, 1, 2, 3, 4, 5)
    Else
        n = vsprintfL(b, "%.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %d %d %d %d %d", 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 9.5, 1, 2, 3, 4, 5)
    End If
    Print #f, "v2 "; n; Left$(b, n)
End Sub
