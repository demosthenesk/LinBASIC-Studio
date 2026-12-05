VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "COrder"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 21 oracle: the order of the DISPIDs of properties and methods (private, friend, interleaved)
Private m_a As Long
Public Pub1 As Long

Public Property Get Mike() As Long
End Property

Public Sub M1()
End Sub

Private Property Get Hidden1() As Long
End Property

Public Property Get Alpha() As Long
End Property

Public Property Let Alpha(ByVal v As Long)
End Property

Friend Sub F1()
End Sub

Public Property Get Zulu() As Long
End Property

Private Sub P1()
End Sub

Public Function M2() As Long
End Function

Public Property Get Bravo() As Long
End Property

Friend Property Get FProp() As Long
End Property

Public Sub M3()
End Sub

Public Property Get Charlie() As Long
End Property
