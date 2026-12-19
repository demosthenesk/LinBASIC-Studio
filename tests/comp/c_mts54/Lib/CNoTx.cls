VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 1  'NoTransactions
END
Attribute VB_Name = "CNoTx"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements ObjectControl
' an object without a transaction (NoTransactions): its row in a database, its vote
Private m_id As Long

Private Sub Class_Initialize()
    m_id = NextId("CNoTx")
    L "Initialize " & TxDesc()
End Sub

Private Sub Class_Terminate()
    L "Terminate"
End Sub

Private Sub ObjectControl_Activate()
    L "Activate " & TxDesc()
End Sub

Private Sub ObjectControl_Deactivate()
    L "Deactivate"
End Sub

Private Function ObjectControl_CanBePooled() As Boolean
    L "CanBePooled"
    ObjectControl_CanBePooled = False
End Function

Private Sub L(ByVal s As String)
    LogLine "    CNoTx#" & m_id & " " & s
End Sub

Public Function Store(ByVal cs As String, ByVal k As String, ByVal how As String) As String
    PutRow cs, k
    L "Store " & how & " " & TxDesc()
    Vote how, "Mts54.CNoTx"
    Store = "ok"
End Function
