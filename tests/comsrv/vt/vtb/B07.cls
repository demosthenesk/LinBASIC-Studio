VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "B07"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Private m_p As String

Public Property Get P() As String
    P = "B07.P:" & m_p
End Property

Public Function A() As String
    A = "B07.A"
End Function

Friend Property Get Q() As String
    Q = "B07.Q"
End Property

Public Property Let Q(ByVal v As String)
    m_p = v
End Property

Public Function B() As String
    B = "B07.B"
End Function

Public Property Let P(ByVal v As String)
    m_p = v
End Property

Public Function Z() As String
    Z = "B07.Z"
End Function

