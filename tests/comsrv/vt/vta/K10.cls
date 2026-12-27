VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "K10"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Friend Function F() As String
    F = "K10.F"
End Function

Public Function A() As String
    A = "K10.A"
End Function

Friend Function G() As String
    G = "K10.G"
End Function

Public Function Z() As String
    Z = "K10.Z"
End Function

