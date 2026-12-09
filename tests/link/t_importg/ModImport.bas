Attribute VB_Name = "ModImport"
Option Explicit
' t_importg (issue #12): t_import with lbimp.lib in the long form of GNU dlltool (made by ../t_import/src/build.sh).
' an object file of the assembler (caller.obj) that calls procedures of DLLs - user32 and
' kernel32 of Windows, and lbimp.dll through its import library lbimp.lib - and Declares of lbimp.dll's procedures
' straight from lbimp.lib. Windows only (WINDOWS-ONLY); the results go to out.txt

Private Declare Function Upper Lib "caller.obj" (ByVal s As String) As Long
Private Declare Function ViaAdd Lib "caller.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function ViaMul Lib "caller.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function ViaSub3 Lib "caller.obj" (ByVal a As Long) As Long
Private Declare Function ViaNeg Lib "caller.obj" (ByVal a As Long) As Long
Private Declare Function ViaImp Lib "caller.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function ViaData Lib "caller.obj" () As Long
Private Declare Function Add Lib "lbimp.lib" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function Mul Lib "lbimp.lib" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function Sub3 CDecl Lib "lbimp.lib" (ByVal a As Long) As Long
Private Declare Function Neg Lib "lbimp.lib" (ByVal a As Long) As Long

Sub Main()
    Dim f As Integer, s As String, n As Long
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    s = "abc"
    n = Upper(s)
    Print #f, s & " " & CStr(n)                    ' ABC 3
    Print #f, CStr(ViaAdd(2, 3))                   ' 5
    Print #f, CStr(ViaMul(6, 7))                   ' 42
    Print #f, CStr(ViaSub3(10))                    ' 7
    Print #f, CStr(ViaNeg(5))                      ' -5
    Print #f, CStr(ViaImp(40, 2))                  ' 42
    Print #f, CStr(ViaData())                      ' 42
    Print #f, CStr(Add(1, 2))                      ' 3
    Print #f, CStr(Mul(3, 4))                      ' 12
    Print #f, CStr(Sub3(4))                        ' 1
    Print #f, CStr(Neg(9))                         ' -9
    Close #f
End Sub
