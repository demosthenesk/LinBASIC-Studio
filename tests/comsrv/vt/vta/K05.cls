VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "K05"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements IP
Private m_n As String

Public Function A() As String
    A = "K05.A"
End Function

Private Property Get IP_N() As String
    IP_N = "K05.IP_N:" & m_n
End Property

Private Property Let IP_N(ByVal RHS As String)
    m_n = RHS
End Property

Private Function IP_Q() As String
    IP_Q = "K05.IP_Q"
End Function

Public Function Z() As String
    Z = "K05.Z"
End Function

