Attribute VB_Name = "ModV"
Option Explicit
Dim gLog As String
Private Sub Lg(ByVal s As String)
    gLog = gLog & s & vbCrLf
End Sub
Private Sub SWAP(A As Variant, B As Variant)
    Dim T As Variant
    T = A
    A = B
    B = T
End Sub
Private Sub SwapIn(ByRef ArrayName As Variant, ByVal i As Single, ByVal j As Single)
    SWAP ArrayName(i), ArrayName(j)
End Sub
Private Sub SetIn(ByRef ArrayName As Variant)
    ArrayName(1) = 99
End Sub
Private Sub Push(ByRef Stack As Variant, ByRef StackPointer As Single, ByVal StackItem As Single)
    If UBound(Stack) < StackPointer + 1 Then ReDim Preserve Stack(1 To StackPointer + 10)
    StackPointer = StackPointer + 1
    Stack(StackPointer) = StackItem
End Sub
Private Sub Keep(A As Variant, B As Variant)
    A = B
End Sub
Private Function Depth(ByVal n As Integer) As Variant
    Dim v As Variant
    If n = 0 Then Depth = 0: Exit Function
    Keep v, Depth(n - 1)
    Depth = v + 1
End Function
Sub Main()
    Dim N() As Single, V As Variant, S() As Single, p As Single, k As Integer, n2 As Integer
    ReDim N(1 To 3)
    N(1) = 10: N(2) = 20: N(3) = 30
    SwapIn N(), 1, 3
    Lg "typed array via Variant: " & N(1) & " " & N(2) & " " & N(3)
    SetIn N()
    Lg "set via Variant: " & N(1)
    V = Array(1, 2, 3)
    SwapIn V, 1, 2
    Lg "Variant array: " & V(0) & " " & V(1) & " " & V(2)
    ReDim S(1 To 2)
    For k = 1 To 25
        Push S(), p, k
    Next k
    Lg "recursive call to ByRef Variant: " & Depth(3)
    Lg "push: p " & p & " ubound " & UBound(S) & " S(25) " & S(25)
    On Error Resume Next
    SwapIn N(), 3, 9
    Lg "out of range err " & Err.Number
    n2 = FreeFile
    Open App.Path & "\expected\p48_varswap.txt" For Output As #n2
    Print #n2, gLog;
    Print #n2, "end"
    Close #n2
End Sub
