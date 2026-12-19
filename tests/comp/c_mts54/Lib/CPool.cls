VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 1  'NoTransactions
END
Attribute VB_Name = "CPool"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements ObjectControl
' object pooling: CanBePooled True; the state an object keeps in the pool
Private m_id As Long
Private m_n As Long

Private Sub Class_Initialize()
    m_id = NextId("CPool")
    L "Initialize"
End Sub

Private Sub Class_Terminate()
    L "Terminate"
End Sub

Private Sub ObjectControl_Activate()
    L "Activate"
End Sub

Private Sub ObjectControl_Deactivate()
    L "Deactivate"
End Sub

Private Function ObjectControl_CanBePooled() As Boolean
    L "CanBePooled"
    ObjectControl_CanBePooled = True
End Function

Private Sub L(ByVal s As String)
    LogLine "    CPool#" & m_id & " " & s
End Sub

Public Function Hit(ByVal done As Boolean) As String
    m_n = m_n + 1
    If done Then GetObjectContext.SetComplete
    Hit = "#" & m_id & " n=" & m_n
End Function
