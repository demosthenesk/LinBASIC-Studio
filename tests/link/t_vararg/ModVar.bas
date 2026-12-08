Attribute VB_Name = "ModVar"
Option Explicit
' t_vararg (issue #11): variadic C procedures of an object file (lbv.obj / lbv.o, src/lbv.c): ByVal ParamArray
' Args() As Any gives them the arguments of "...", ByRef ParamArray Args() As Any a va_list of them.
Private Declare Function LbvSum CDecl Lib "lbv.obj" (ByVal n As Long, ByVal ParamArray Args() As Any) As Double
Private Declare Function LbvMix CDecl Lib "lbv.obj" (ByVal sOut As String, ByVal spec As String, _
    ByVal ParamArray Args() As Any) As Long
Private Declare Function LbvList CDecl Lib "lbv.obj" (ByVal sOut As String, ByVal spec As String, _
    ByRef ParamArray Args As Any()) As Long

Sub Main()
    Dim f As Integer, b As String, n As Long, s As Single, c As Currency, v As Variant
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Print #f, "sum0 "; LbvSum(0)
    Print #f, "sum1 "; LbvSum(1, 1.5)
    Print #f, "sum4 "; LbvSum(4, 1.5, 2.5, 3.5, 4.5)
    Print #f, "sum9 "; LbvSum(9, 1#, 2#, 3#, 4#, 5#, 6#, 7#, 8#, 9#)
    s = 0.25: v = 0.75
    Print #f, "sum2 "; LbvSum(3, s, v, CDbl(2))
    b = String$(200, 0)
    c = 12345.6789@
    n = LbvMix(b, "isdq", 42, "text", 2.5, c)
    Print #f, "mix "; n; Left$(b, InStr(b, vbNullChar) - 1)
    n = LbvMix(b, "dididididid", 1.5, 1, 2.5, 2, 3.5, 3, 4.5, 4, 5.5, 5, 6.5)
    Print #f, "mix2 "; n; Left$(b, InStr(b, vbNullChar) - 1)
    n = LbvMix(b, "")
    Print #f, "mix0 "; n; Left$(b, InStr(b, vbNullChar) - 1)
    n = LbvList(b, "sidq", "list", -7, 0.125, c)
    Print #f, "list "; n; Left$(b, InStr(b, vbNullChar) - 1)
    n = LbvList(b, "")
    Print #f, "list0 "; n
    Close #f
End Sub
