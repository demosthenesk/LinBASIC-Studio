VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "B02"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements J1
Implements J3
Implements J0

Public Function A() As String
    A = "B02.A"
End Function

Public Function Z() As String
    Z = "B02.Z"
End Function

Private Function J1_M1() As String
    J1_M1 = "B02.J1_M1"
End Function

Private Function J3_M1() As String
    J3_M1 = "B02.J3_M1"
End Function

Private Function J3_M2() As String
    J3_M2 = "B02.J3_M2"
End Function

Private Function J3_M3() As String
    J3_M3 = "B02.J3_M3"
End Function

