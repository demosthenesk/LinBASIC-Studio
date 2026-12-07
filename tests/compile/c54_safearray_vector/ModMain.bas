Attribute VB_Name = "ModMain"
Option Explicit
Private Declare Function EmptyByteArray Lib "oleaut32" Alias "SafeArrayCreateVector" (Optional ByVal VarType As VbVarType = vbByte, Optional ByVal Low As Long = 0, Optional ByVal Count As Long = 0) As Byte()
Public Declare Function EmptyLongArray Lib "oleaut32" Alias "SafeArrayCreateVector" (Optional ByVal vt As VbVarType = vbLong, Optional ByVal lLow As Long = 0, Optional ByVal lCount As Long = 0) As Long()

Sub Main()
    Dim b() As Byte, l() As Long, i As Long
    b = EmptyByteArray()
    Log "b " & LBound(b) & " " & UBound(b)
    b = EmptyByteArray(, 1, 3)
    Log "b " & LBound(b) & " " & UBound(b) & " " & b(1) & " " & b(3)
    b(2) = 7
    Log "b2 " & b(2)
    l = EmptyLongArray(lCount:=2)
    Log "l " & LBound(l) & " " & UBound(l) & " " & l(1)
    l = EmptyLongArray(lLow:=-2, lCount:=1)
    Log "l " & LBound(l) & " " & UBound(l)
    Log "u " & UBound(EmptyByteArray())
    ReDim Preserve b(1 To 5)
    Log "r " & UBound(b) & " " & b(2)
    b = EmptyByteArray(Count:=0, Low:=4)
    Log "b " & LBound(b) & " " & UBound(b)
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
