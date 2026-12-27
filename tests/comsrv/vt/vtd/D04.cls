VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "D04"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Private k As Long

Private Sub Class_Initialize()
    k = 1
End Sub

Public Function A() As String
    A = "D04.A"
End Function

Private Sub Class_Terminate()
    k = 2
End Sub

Public Function Z() As String
    Z = "D04.Z"
End Function

