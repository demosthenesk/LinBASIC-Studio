Attribute VB_Name = "Mod1"
' c71 (Phase 36, VB6 oracle VB-TESTS/DEV-36 s4): the order of calls in & chains - calls giving a String and calls
' giving a number, and Declares, which VB6 makes before the other calls of the expression
Option Explicit
Private Declare Function lstrlenW Lib "kernel32" (ByVal p As Long) As Long
Private lg As String, g As String
Private Function S(ByVal v As Long) As String
    lg = lg & "S" & v & " "
    g = g & "x"
    S = "s"
End Function
Private Function N(ByVal v As Long) As Long
    lg = lg & "N" & v & " "
    N = v
End Function
Private Function I(ByVal v As Long) As Integer
    lg = lg & "I" & v & " "
    I = v
End Function
Private Function D(ByVal v As Long) As Double
    lg = lg & "D" & v & " "
    D = v
End Function
Private Function B(ByVal v As Long) As Boolean
    lg = lg & "B" & v & " "
    B = True
End Function
Private Function V(ByVal x As Long) As Variant
    lg = lg & "V" & x & " "
    V = x
End Function
Private Function PS(ByVal x As Long) As String
    lg = lg & "PS" & x & " "
    PS = "p"
End Function
Private Function Ln() As Long          ' the length of g through a Declare: when it was called
    Ln = 0
End Function
Sub Main()
    Dim f As Integer, t As String, r As Variant, nn As Long
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    lg = "": t = S(1) & N(2): Print #f, "S&N: "; lg
    lg = "": t = N(1) & S(2): Print #f, "N&S: "; lg
    lg = "": t = S(1) & N(2) & S(3) & N(4): Print #f, "S&N&S&N: "; lg
    lg = "": t = "x" & S(1) & "y" & N(2) & "z": Print #f, "x&S&y&N&z: "; lg
    lg = "": t = S(1) & I(2): Print #f, "S&I: "; lg
    lg = "": t = S(1) & D(2): Print #f, "S&D: "; lg
    lg = "": t = S(1) & B(2): Print #f, "S&B: "; lg
    lg = "": t = S(1) & V(2): Print #f, "S&V: "; lg
    lg = "": r = S(1) & V(2) & N(3): Print #f, "S&V&N (Variant): "; lg
    lg = "": t = S(1) & CStr(N(2)): Print #f, "S&CStr(N): "; lg
    lg = "": t = S(1) & (N(2) + N(3)): Print #f, "S&(N+N): "; lg
    lg = "": t = PS(N(1)) & PS(N(2)): Print #f, "PS(N)&PS(N): "; lg
    lg = "": t = S(1) & PS(N(2)): Print #f, "S&PS(N): "; lg
    lg = "": t = PS(N(1)) & N(2): Print #f, "PS(N)&N: "; lg
    lg = "": t = N(1) & N(2): Print #f, "N&N: "; lg
    lg = "": t = S(1) & S(2) & N(3): Print #f, "S&S&N: "; lg
    g = ""
    t = S(1) & lstrlenW(StrPtr(g))
    Print #f, "S & Declare: "; t
    g = ""
    t = S(1) & S(2) & lstrlenW(StrPtr(g)) & S(3)
    Print #f, "S & S & Declare & S: "; t
    g = ""
    t = CStr(lstrlenW(StrPtr(g))) & S(1)
    Print #f, "Declare & S: "; t
    g = ""
    nn = Len(S(1)) + lstrlenW(StrPtr(g))
    Print #f, "Len(S) + Declare: "; nn
    g = "": lg = ""
    t = S(1) & Len(g)
    Print #f, "S & Len(g): "; t
    lg = "": Print #f, "print: "; S(1); N(2): Print #f, lg
    Print #f, "end"
    Close #f
End Sub
