VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CCalc65"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Attribute VB_Description = "A calculator that runs on another computer"
Option Explicit
Private Declare Function GetComputerName Lib "kernel32" Alias "GetComputerNameA" (ByVal lpBuffer As String, nSize As Long) As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long

Public Enum Calc65Mode
    cmAdd = 1
    cmMul = 2
End Enum

Public Event Changed(ByVal Total As Long)
Private m_Total As Long
Private m_Mode As Calc65Mode
Private m_Items(9) As String

Public Property Get Total() As Long
Attribute Total.VB_UserMemId = 0
    Total = m_Total
End Property

Public Property Get Mode() As Calc65Mode
    Mode = m_Mode
End Property

Public Property Let Mode(ByVal v As Calc65Mode)
    m_Mode = v
End Property

Public Function Add(ByVal n As Long) As Long
Attribute Add.VB_Description = "Adds a positive number"
    If n < 0 Then Err.Raise vbObjectError + 1, "RaSrv65.CCalc65", "Only positive numbers"
    m_Total = m_Total + n
    RaiseEvent Changed(m_Total)
    Add = m_Total
End Function

Public Sub Twice(ByRef v As Long)
    v = v * 2
End Sub

Public Function Echo(ByVal v As Variant) As String
    Dim i As Long, s As String
    If IsArray(v) Then
        For i = LBound(v) To UBound(v)
            s = s & TypeName(v(i)) & ":" & v(i) & " "
        Next
        Echo = "array(" & LBound(v) & " to " & UBound(v) & ") " & s
    Else
        Echo = TypeName(v) & ":" & v
    End If
End Function

Public Function NewItem(ByVal Name As String) As CItem65
    Set NewItem = New CItem65
    NewItem.Name = Name
End Function

Public Function Info(ByVal ClientMachine As String, ByVal ClientPid As Long) As String
    Dim b As String, n As Long, m As String
    b = String$(256, 0): n = 256
    If GetComputerName(b, n) Then m = Left$(b, n)
    Info = IIf(StrComp(ClientMachine, m, vbTextCompare) = 0, "same machine", "other machine") & ", " & _
        IIf(ClientPid = GetCurrentProcessId(), "same process", "other process") & ", " & App.EXEName & ", [" & Command$ & "]"
End Function

' ---- Phase 65 part 2 (v2, binary compatible with v1): the members that show how each type travels
Public Function Back(ByVal v As Variant) As Variant
    If IsObject(v) Then Set Back = v Else Back = v
End Function

Public Sub SetRef(ByRef v As Variant, ByVal w As Variant)
    If IsObject(w) Then Set v = w Else v = w
End Sub

Public Sub SetStr(ByRef s As String)
    s = s & "!" & ChrW$(&H3C0)
End Sub

Public Function RefTyped(ByRef a As Integer, ByRef b As Double, ByRef c As Date, ByRef d As Boolean, ByRef e As Currency, ByRef f As Byte) As Long
    a = a + 1: b = b * 2: c = c + 1: d = Not d: e = e + 0.5: f = f + 1
    RefTyped = 6
End Function

Public Function Arr(ByVal kind As Integer) As Variant
    Dim a(1 To 3) As Long, s(2) As String, d(0 To 1, 0 To 2) As Double, b() As Byte, e() As String, i As Long, j As Long
    Select Case kind
    Case 1: a(1) = 10: a(2) = 20: a(3) = 30: Arr = a
    Case 2: s(0) = "x": s(1) = "": s(2) = "zz" & ChrW$(&H3C0): Arr = s
    Case 3
        For i = 0 To 1: For j = 0 To 2: d(i, j) = i * 10 + j + 0.5: Next: Next
        Arr = d
    Case 4: Arr = Array(1&, "two", CDate("2026-12-25 08:15:00"), Null, Empty, True, CCur(2.5), CByte(7))
    Case 5: b = StrConv("AB", vbFromUnicode): Arr = b
    Case 6: Arr = e
    Case 7: Arr = Split("")
    End Select
End Function

Public Function Opt(Optional ByVal a As Variant, Optional ByVal b As Long = 7) As String
    If IsMissing(a) Then Opt = "missing " & b Else Opt = TypeName(a) & ":" & a & " " & b
End Function

Public Property Get Item(ByVal i As Long) As String
    Item = m_Items(i)
End Property

Public Property Let Item(ByVal i As Long, ByVal s As String)
    m_Items(i) = s
End Property

Public Function Fail(ByVal n As Long) As Long
    Dim o As Object
    Select Case n
    Case 1: Err.Raise vbObjectError + 1000, "CCalc65.Fail", "custom failure", "calc.hlp", 1234
    Case 2: Fail = 1 \ (n - 2)
    Case 3: Err.Raise 5
    Case 4: o.Foo
    Case 5: Err.Raise 1001, , "plain number"
    End Select
End Function

Public Function Obj(ByVal o As Object) As String
    If o Is Nothing Then Obj = "Nothing" Else Obj = TypeName(o)
End Function

Public Function Big(ByVal n As Long) As String
    Big = String$(n, "x") & "end"
End Function

Public Function Many(ByVal a As Byte, ByVal b As Integer, ByVal c As Long, ByVal d As Single, ByVal e As Double, ByVal f As Currency, ByVal g As Date, ByVal h As Boolean, ByVal s As String) As String
    Many = a & "|" & b & "|" & c & "|" & d & "|" & e & "|" & f & "|" & Format$(g, "yyyy-mm-dd hh:nn:ss") & "|" & h & "|" & s
End Function

Public Function Count(ParamArray p() As Variant) As String
    Dim i As Long, s As String
    For i = LBound(p) To UBound(p)
        s = s & TypeName(p(i)) & " "
    Next
    Count = (UBound(p) - LBound(p) + 1) & ": " & s
End Function
