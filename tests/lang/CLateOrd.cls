VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CLateOrd"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Function Bump() As Long
    LoBump0
    Bump = 6
End Function

Public Function BumpS() As String
    LoBump0
    BumpS = "r"
End Function

Public Property Get Num() As Long
    LoBump0
    Num = 6
End Property

Public Function Self() As Object
    Set Self = Me
End Function

Public Function Two(ByVal a As Long, ByVal b As Long) As Long
    Two = a * 100 + b
End Function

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

