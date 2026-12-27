VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "K13"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Public Function A() As String
    A = "K13.A"
End Function

Public Function Op(Optional ByVal x As Long = 5, Optional y As Variant) As String
    Op = "K13.Op:" & x & ":" & IsMissing(y)
End Function

Public Function PA(ParamArray v() As Variant) As String
    PA = "K13.PA:" & (UBound(v) - LBound(v) + 1)
End Function

Public Function Z() As String
    Z = "K13.Z"
End Function

