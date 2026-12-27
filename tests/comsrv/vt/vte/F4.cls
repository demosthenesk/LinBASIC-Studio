VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "F4"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements E6
Implements E2
Implements E1

Public Function A() As String
    A = "F4.A"
End Function

Public Function Z() As String
    Z = "F4.Z"
End Function

Private Function E6_M1() As String
    E6_M1 = "F4.E6_M1"
End Function

Private Function E2_M1() As String
    E2_M1 = "F4.E2_M1"
End Function

Private Function E1_M1() As String
    E1_M1 = "F4.E1_M1"
End Function

