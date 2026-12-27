VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "D03"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements Z1
Implements A9

Public Function A() As String
    A = "D03.A"
End Function

Public Function Z() As String
    Z = "D03.Z"
End Function

Private Function Z1_M1() As String
    Z1_M1 = "D03.Z1_M1"
End Function

Private Function A9_M1() As String
    A9_M1 = "D03.A9_M1"
End Function

