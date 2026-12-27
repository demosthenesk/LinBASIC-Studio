VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "H1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements G3
Implements G1
Implements G2

Public Function A() As String
    A = "H1.A"
End Function

Public Function Z() As String
    Z = "H1.Z"
End Function

Private Function G3_M1() As String
    G3_M1 = "H1.G3_M1"
End Function

Private Function G1_M1() As String
    G1_M1 = "H1.G1_M1"
End Function

Private Function G2_M1() As String
    G2_M1 = "H1.G2_M1"
End Function

