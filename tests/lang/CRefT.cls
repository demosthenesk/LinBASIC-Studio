VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CRefT"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mNum As Integer

Public Function RefT(ByRef a As Integer) As Long
    a = a + 1
    RefT = 6
End Function

Public Function RefL(ByRef a As Long) As Long
    a = a + 1
    RefL = 7
End Function

Public Function RefV(ByRef a As Variant) As Long
    a = a + 1
    RefV = 8
End Function

Public Function RefS(ByRef s As String) As String
    s = s & "!"
    RefS = "r"
End Function

Public Sub RefSub(ByRef a As Integer)
    a = a + 1
End Sub

Public Function RefErr(ByRef a As Integer) As Long
    a = a + 1
    Err.Raise 5
End Function

Public Function Both(ByRef a As Integer, ByRef b As Integer) As Long
    a = a + 1
    b = b + 10
    Both = a * 100 + b
End Function

Public Function Two(ByVal a As Long, ByVal b As Long) As Long
    Two = a * 100 + b
End Function

Public Function Echo(ByVal a As Long) As Long
    Echo = a
End Function

Public Function RefObj(ByRef a As Integer) As CRefT
    a = a + 1
    Set RefObj = Me
End Function

Public Property Get P(ByRef a As Integer) As Long
    a = a + 1
    P = 9
End Property

Public Property Let P(ByRef a As Integer, ByVal v As Long)
    a = a + 10
End Property

Public Property Get Num() As Integer
    Num = mNum
End Property

Public Property Let Num(ByVal v As Integer)
    mNum = v
End Property

Public Function ReadG() As Integer
    ReadG = gRef
End Function
