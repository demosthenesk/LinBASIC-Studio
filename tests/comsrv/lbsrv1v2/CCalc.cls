VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CCalc"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Attribute VB_Description = "A calculator of the oracle"
Option Explicit
' Phase 21 oracle: a MultiUse class of an ActiveX DLL - default property, methods of every kind of parameter,
' Optional, ParamArray, arrays, a public UDT and Enum, Err.Raise, events

Public Enum CalcMode
    cmAdd = 1
    cmMul = 2
End Enum

Public Type CalcPair
    A As Long
    B As Double
    Name As String
End Type

Public Event Changed(ByVal NewValue As Long, Cancel As Boolean)

Private m_Value As Long
Private m_Mode As CalcMode
Public Tag As String

Public Property Get Value() As Long
Attribute Value.VB_UserMemId = 0
Attribute Value.VB_Description = "The value"
    Value = m_Value
End Property

Public Property Let Value(ByVal v As Long)
    Dim c As Boolean
    RaiseEvent Changed(v, c)
    If Not c Then m_Value = v
End Property

Public Property Get Mode() As CalcMode
    Mode = m_Mode
End Property

Public Property Let Mode(ByVal m As CalcMode)
    m_Mode = m
End Property

Public Function Add(ByVal a As Long, ByVal b As Long) As Long
    Add = a + b
End Function

Public Function Calc(ByVal a As Double, Optional ByVal b As Double = 2, Optional c As Variant) As Double
    If m_Mode = cmMul Then Calc = a * b Else Calc = a + b
    If Not IsMissing(c) Then Calc = Calc + c
End Function

Public Sub Twice(ByRef n As Long, ByRef s As String)
    n = n * 2
    s = s & s
End Sub

Public Function Sum(ParamArray items() As Variant) As Double
    Dim v As Variant
    For Each v In items
        Sum = Sum + v
    Next
End Function

Public Function MakeArray(ByVal n As Long) As Long()
    Dim a() As Long, i As Long
    ReDim a(1 To n)
    For i = 1 To n: a(i) = i * i: Next
    MakeArray = a
End Function

Public Function Total(a() As Long) As Long
    Dim i As Long
    For i = LBound(a) To UBound(a): Total = Total + a(i): Next
End Function

Public Function Pair(ByVal a As Long) As CalcPair
    Pair.A = a
    Pair.B = a / 4
    Pair.Name = "pair" & a
End Function

Public Function Fail(ByVal n As Long) As Long
    Err.Raise vbObjectError + 513 + n, "LbSrv1.CCalc", "Failure number " & n
End Function

Public Function MakeHidden(ByVal s As String) As CHidden
    Dim h As New CHidden
    h.Text = s
    Set MakeHidden = h
End Function

Public Function Items() As CItems
    Set Items = New CItems
End Function

Friend Sub FriendOnly()
End Sub

Private Sub Class_Initialize()
    m_Mode = cmAdd
End Sub

Public Function Triple(ByVal n As Long) As Long
    Triple = n * 3
End Function

Public Property Get Version() As String
    Version = "2"
End Property
