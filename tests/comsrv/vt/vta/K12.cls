VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "K12"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Private m_p As String
Private m_q As Object
Private m_r As Variant

Public Property Let P(ByVal v As String)
    m_p = v
End Property

Public Function A() As String
    A = "K12.A"
End Function

Public Property Get P() As String
    P = "K12.P:" & m_p
End Property

Public Property Set Q(ByVal v As Object)
    Set m_q = v
End Property

Public Property Get Q() As Object
    Set Q = m_q
End Property

Public Property Let R(ByVal v As Variant)
    m_r = v
End Property

Public Property Set R(ByVal v As Variant)
    Set m_r = v
End Property

Public Property Get R() As Variant
    R = "K12.R:" & m_r
End Property

Public Function Z() As String
    Z = "K12.Z"
End Function

