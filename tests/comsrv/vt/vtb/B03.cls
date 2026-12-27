VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "B03"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements J1

Public Function A() As String
    A = "B03.A"
End Function

Friend Function F() As String
    F = "B03.F"
End Function

Private Function J1_M1() As String
    J1_M1 = "B03.J1_M1"
End Function

Public Property Get P() As String
    P = "B03.P"
End Property

Public Function Z() As String
    Z = "B03.Z"
End Function

