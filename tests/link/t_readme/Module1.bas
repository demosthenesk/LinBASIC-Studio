Attribute VB_Name = "Module1"
Option Explicit
' t_readme: the example of the README (C and assembler code: object files), as it is there; the results go to out.txt

Private Type RECTL
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function AddS Lib "mycode.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function AddC CDecl Lib "mycode.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function Average Lib "mycode.obj" (v As Double, ByVal n As Long) As Double
Private Declare Sub Upper Lib "mycode.obj" (ByVal s As String)
Private Declare Function Area Lib "mycode.obj" (r As RECTL) As Long
Private Declare Function AddTax Lib "mycode.obj" (ByVal price As Currency, ByVal percent As Long) As Currency
Private Declare Function Hello Lib "mycode.obj" (ByVal name As String) As String
Private Declare Function Triple Lib "triple.obj" (ByVal n As Long) As Long

Sub Main()
    Dim f As Integer, v(2) As Double, s As String, r As RECTL
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Print #f, CStr(AddS(2, 3))                     ' 5
    Print #f, CStr(AddC(40, 2))                    ' 42
    v(0) = 1: v(1) = 2: v(2) = 6
    Print #f, CStr(Average(v(0), 3))               ' 3
    s = "abc"
    Upper s
    Print #f, s                              ' ABC
    r.Right = 4: r.Bottom = 3
    Print #f, CStr(Area(r))                        ' 12
    Print #f, CStr(AddTax(19.99@, 24))             ' 24.7876
    Print #f, Hello("world")                 ' Hello, WORLD!
    Print #f, CStr(Triple(14))                     ' 42
    Close #f
End Sub
