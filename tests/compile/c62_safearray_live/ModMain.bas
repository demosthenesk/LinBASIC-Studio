Attribute VB_Name = "ModMain"
Option Explicit
Private Type SafeArray1d
    cDims As Integer
    fFeatures As Integer
    cbElements As Long
    cLocks As Long
    pvData As Long
    cElements As Long
    lLbound As Long
End Type
Private Type R4
    a As Long
    b As Long
End Type
Private Declare Sub PutMem4 Lib "msvbvm60" (ByVal Addr As Long, ByVal NewVal As Long)
Private Declare Function VarPtrArray Lib "msvbvm60" Alias "VarPtr" (Arr() As Any) As Long
Private mSA As SafeArray1d
Private mR() As R4
Private mL() As Long
Private mV() As Variant
Sub W(ParamArray Args() As Variant)
    Dim L() As Variant
    L = Args
    F CStr(L(0)), L(1), UBound(L)
End Sub
Sub F(ByRef T As String, ByRef First As Variant, ByVal n As Long)
    Dim i As Long, s As String
    mSA.cDims = 1: mSA.cbElements = 16: mSA.cElements = n: mSA.pvData = VarPtr(First): mSA.lLbound = 0
    PutMem4 VarPtrArray(mV), VarPtr(mSA)
    s = T & " " & UBound(mV)
    For i = 0 To UBound(mV)
        s = s & " " & TypeName(mV(i)) & "=" & mV(i)
    Next
    PutMem4 VarPtrArray(mV), 0
    Log s
End Sub
Sub Main()
    Dim x(2) As R4, y(3) As Long, i As Long
    For i = 0 To 2: x(i).a = i * 10: x(i).b = i * 100: Next
    For i = 0 To 3: y(i) = i + 7: Next
    mSA.cDims = 1: mSA.cbElements = 8: mSA.cElements = 1
    PutMem4 VarPtrArray(mR), VarPtr(mSA)
    mSA.pvData = VarPtr(x(1))
    Log mR(0).a & " " & mR(0).b
    mR(0).a = 55
    mSA.pvData = VarPtr(x(2))
    Log mR(0).a & " " & mR(0).b & " " & x(1).a
    PutMem4 VarPtrArray(mR), 0
    mSA.cbElements = 4: mSA.cElements = 2: mSA.pvData = 0
    PutMem4 VarPtrArray(mL), VarPtr(mSA)
    mSA.pvData = VarPtr(y(1))
    Log UBound(mL) & " " & mL(0) & " " & mL(1)
    mSA.cElements = 3
    Log UBound(mL) & " " & mL(2)
    PutMem4 VarPtrArray(mL), 0
    W "fmt", 15, 14, 9
    W "fmt2", "abc", 2.5
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
