Attribute VB_Name = "Module1"
Option Explicit
Public gA As Long
'@TOP

Sub Main()
    Dim m As Long
    m = 3
    Work 7
    'MAIN
    Other 5
    Out "end m=" & m & " gA=" & gA
End Sub

Sub Work(ByVal n As Long)
    Dim i As Long, s As String
    Dim k As Integer, arr(3) As Long
    Static st As Long
    i = 1
    s = "a"
    Stop
    'CUR
    Out "work n=" & n & " i=" & i & " s=" & s & " st=" & st & " ub=" & UBound(arr)
End Sub

Sub Other(ByVal n As Long)
    'OTH
    Out "other n=" & n
End Sub

Sub Out(t As String)
    Dim f As Integer
    f = 1
    Debug.Print t
    f = 2
    f = 3
End Sub
'@END
