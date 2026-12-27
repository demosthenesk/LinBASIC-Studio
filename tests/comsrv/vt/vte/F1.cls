VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "F1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements E4
Implements E3
Implements E1
Implements E5
Implements E2

Public Function A() As String
    A = "F1.A"
End Function

Public Function Z() As String
    Z = "F1.Z"
End Function

Private Function E4_M1() As String
    E4_M1 = "F1.E4_M1"
End Function

Private Function E4_M2() As String
    E4_M2 = "F1.E4_M2"
End Function

Private Function E1_M1() As String
    E1_M1 = "F1.E1_M1"
End Function

Private Function E2_M1() As String
    E2_M1 = "F1.E2_M1"
End Function

