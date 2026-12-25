VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CTypeT"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Function RB(ByRef a As Byte) As String
    RB = TypeName(a) & ":" & a
End Function

Public Function VB(ByVal a As Byte) As String
    VB = TypeName(a) & ":" & a
End Function

Public Function RI(ByRef a As Integer) As String
    RI = TypeName(a) & ":" & a
End Function

Public Function VI(ByVal a As Integer) As String
    VI = TypeName(a) & ":" & a
End Function

Public Function RL(ByRef a As Long) As String
    RL = TypeName(a) & ":" & a
End Function

Public Function VL(ByVal a As Long) As String
    VL = TypeName(a) & ":" & a
End Function

Public Function RS(ByRef a As Single) As String
    RS = TypeName(a) & ":" & a
End Function

Public Function VS(ByVal a As Single) As String
    VS = TypeName(a) & ":" & a
End Function

Public Function RD(ByRef a As Double) As String
    RD = TypeName(a) & ":" & a
End Function

Public Function VD(ByVal a As Double) As String
    VD = TypeName(a) & ":" & a
End Function

Public Function RC(ByRef a As Currency) As String
    RC = TypeName(a) & ":" & a
End Function

Public Function VC(ByVal a As Currency) As String
    VC = TypeName(a) & ":" & a
End Function

Public Function RT(ByRef a As Date) As String
    RT = TypeName(a) & ":" & a
End Function

Public Function VT(ByVal a As Date) As String
    VT = TypeName(a) & ":" & a
End Function

Public Function RO(ByRef a As Boolean) As String
    RO = TypeName(a) & ":" & a
End Function

Public Function VO(ByVal a As Boolean) As String
    VO = TypeName(a) & ":" & a
End Function

Public Function RStr(ByRef a As String) As String
    RStr = TypeName(a) & ":" & a
End Function

Public Function VStr(ByVal a As String) As String
    VStr = TypeName(a) & ":" & a
End Function

Public Function RV(ByRef a As Variant) As String
    RV = TypeName(a) & ":" & a
End Function

Public Function VV(ByVal a As Variant) As String
    VV = TypeName(a) & ":" & a
End Function

Public Function RObj(ByRef a As Object) As String
    If a Is Nothing Then RObj = "Nothing" Else RObj = TypeName(a)
End Function

Public Function RCls(ByRef a As CTypeT) As String
    If a Is Nothing Then RCls = "Nothing" Else RCls = TypeName(a)
End Function

Public Function VObj(ByVal a As Object) As String
    If a Is Nothing Then VObj = "Nothing" Else VObj = TypeName(a)
End Function

Public Function VCls(ByVal a As CTypeT) As String
    If a Is Nothing Then VCls = "Nothing" Else VCls = TypeName(a)
End Function

Public Function RArr(a() As Long) As String
    RArr = "Long() " & UBound(a)
End Function

Public Sub SetI(ByRef a As Integer)
    a = 99
End Sub

Public Sub SetV(ByRef a As Variant)
    a = "set"
End Sub

