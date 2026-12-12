VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 4  'RequiresNewTransaction
END
Attribute VB_Name = "CNewTx"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements ObjectControl
Private m_id As Long
Private m_n As Long

Private Sub Class_Initialize()
    gN = gN + 1
    m_id = gN
    L "Initialize " & CtxDesc()
End Sub

Private Sub Class_Terminate()
    L "Terminate " & CtxDesc()
End Sub

Private Sub ObjectControl_Activate()
    L "Activate " & CtxDesc()
End Sub

Private Sub ObjectControl_Deactivate()
    L "Deactivate " & CtxDesc()
End Sub

Private Function ObjectControl_CanBePooled() As Boolean
    L "CanBePooled"
    ObjectControl_CanBePooled = False
End Function

Private Sub L(ByVal s As String)
    LogLine "  " & TypeName(Me) & "#" & m_id & " " & s
End Sub

Public Function Info() As String
    Info = CtxDesc()
End Function

Public Function Sec() As String
    Sec = SecDesc()
End Function

Public Function Inc() As Long
    m_n = m_n + 1
    Inc = m_n
End Function

Public Sub Done()
    GetObjectContext.SetComplete
End Sub

Public Sub Abort()
    GetObjectContext.SetAbort
End Sub

Public Sub EnableC()
    GetObjectContext.EnableCommit
End Sub

Public Sub DisableC()
    GetObjectContext.DisableCommit
End Sub

Public Function Child(ByVal progid As String, ByVal how As Integer, ByVal act As Integer) As String
    Child = DoChild(progid, how, act)
End Function

Public Function Safe() As String
    Safe = SafeDesc(Me)
End Function

Public Function Left1(ByVal k As Integer) As String
    Left1 = ErrLeft(k)
End Function

Public Function Spm() As String
    Spm = SpmInc()
End Function

Public Function Fail() As Long
    GetObjectContext.SetAbort
    Err.Raise vbObjectError + 40, "CNewTx", "failed on purpose"
End Function
