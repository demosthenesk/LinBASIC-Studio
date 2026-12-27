VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "X1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements XI
Public O As Object

Public Function A() As String
    A = "X1.A"
End Function

Public Function Z() As String
    Z = "X1.Z"
End Function

Private Function XI_M1() As String
    XI_M1 = "X1.XI_M1"
End Function

