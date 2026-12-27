VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "K21"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements K00

Public Function A() As String
    A = "K21.A"
End Function

Private Function K00_A() As String
    K00_A = "K21.K00_A"
End Function

Private Function K00_Z() As String
    K00_Z = "K21.K00_Z"
End Function

Public Function Z() As String
    Z = "K21.Z"
End Function

