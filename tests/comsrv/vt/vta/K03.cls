VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "K03"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements I1
Implements I3

Public Function A() As String
    A = "K03.A"
End Function

Private Function I1_M1() As String
    I1_M1 = "K03.I1_M1"
End Function

Private Function I3_M1() As String
    I3_M1 = "K03.I3_M1"
End Function

Private Function I3_M2() As String
    I3_M2 = "K03.I3_M2"
End Function

Private Function I3_M3() As String
    I3_M3 = "K03.I3_M3"
End Function

Public Function Z() As String
    Z = "K03.Z"
End Function

