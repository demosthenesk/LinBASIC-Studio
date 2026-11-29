Attribute VB_Name = "ModLink"
Option Explicit
' t_link: procedures of an object file linked into the program (Declare ... Lib "lbx.obj"); the VB6 oracle calls the
' same procedures in a DLL (VB-TESTS/DEV-15/link, Lib "lbx.dll", without the CDecl ones and LbxTriple)
Private Declare Function LbxAdd Lib "lbx.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function LbxMulD Lib "lbx.obj" (ByVal a As Double, ByVal b As Double) As Double
Private Declare Function LbxHalfF Lib "lbx.obj" (ByVal f As Single) As Single
Private Declare Function LbxCurAdd Lib "lbx.obj" (ByVal a As Currency, ByVal b As Currency) As Currency
Private Declare Function LbxMix Lib "lbx.obj" (ByVal a As Long, ByVal b As Double, ByVal c As Single, ByVal d As Currency, ByVal e As Integer, ByVal f As Byte) As Double
Private Declare Function LbxStrLen Lib "lbx.obj" (ByVal s As String) As Long
Private Declare Sub LbxUpper Lib "lbx.obj" (ByVal s As String)
Private Declare Sub LbxSwap Lib "lbx.obj" (a As Long, b As Long)
Private Declare Function LbxFormat Lib "lbx.obj" (ByVal v As Long, ByVal sOut As String, ByVal cap As Long) As Long
Private Declare Function LbxCalls Lib "lbx.obj" () As Long
Private Declare Function LbxMany Lib "lbx.obj" (ByVal a1 As Long, ByVal a2 As Double, ByVal a3 As Long, ByVal a4 As Double, ByVal a5 As Long, ByVal a6 As Double, ByVal a7 As Long, ByVal a8 As Double, ByVal a9 As Long, ByVal a10 As Double) As Double
Private Declare Function LbxSubC CDecl Lib "lbx.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function LbxDivC CDecl Lib "lbx.obj" (ByVal a As Double, ByVal b As Double) As Double
Private Declare Function LbxTriple Lib "lbxs.obj" (ByVal n As Long) As Long
Dim f As Integer

Sub P(s As String)
    Print #f, s
End Sub

Sub Main()
    Dim s As String, a As Long, b As Long, n As Long
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    P "add " & LbxAdd(2, 3)
    P "muld" & Str$(LbxMulD(1.5, 2.25))
    P "halff" & Str$(LbxHalfF(5))
    P "curadd" & Str$(LbxCurAdd(1.2345@, 2.5@))
    P "mix" & Str$(LbxMix(1, 2.5, 0.25, 3.5@, 4, 5))
    P "strlen " & LbxStrLen("hello")
    s = "abc def"
    LbxUpper s
    P "upper " & s
    a = 1: b = 2
    LbxSwap a, b
    P "swap " & a & " " & b
    s = String$(20, " ")
    n = LbxFormat(42, s, 20)
    P "format " & n & " [" & Left$(s, n) & "]"
    P "many" & Str$(LbxMany(1, 1.5, 2, 2.5, 3, 3.5, 4, 4.5, 5, 5.5))
    P "calls " & LbxCalls()
   P "subc " & LbxSubC(10, 3)
   P "divc" & Str$(LbxDivC(1, 4))
   P "triple " & LbxTriple(14)
    Close #f
End Sub
