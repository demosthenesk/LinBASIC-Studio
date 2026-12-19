VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 2  'RequiresTransaction
END
Attribute VB_Name = "CTx"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements ObjectControl
' the root of a transaction: a row in each of two databases, then its vote
Private m_id As Long

Private Sub Class_Initialize()
    m_id = NextId("CTx")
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
    LogLine "  CTx#" & m_id & " " & s
End Sub

Public Function Work(ByVal csa As String, ByVal csb As String, ByVal k As String, ByVal how As String) As String
    PutRow csa, k
    PutRow csb, k
    L "Work " & how & " " & TxDesc()
    Vote how, "Mts54.CTx"
    Work = "ok"
End Function

' a row in A, the child's row in B (child: a ProgID made by CreateInstance, or "*ProgID" by CreateObject)
Public Function Nested(ByVal csa As String, ByVal csb As String, ByVal k As String, ByVal child As String, _
                       ByVal childHow As String, ByVal how As String) As String
    Dim o As Object, r As String
    PutRow csa, k
    If Left$(child, 1) = "*" Then
        Set o = CreateObject(Mid$(child, 2))
    Else
        Set o = GetObjectContext.CreateInstance(child)
    End If
    On Error Resume Next
    r = o.Store(csb, k, childHow)
    If Err.Number Then r = ErrText()
    On Error GoTo 0
    Set o = Nothing
    L "Nested child " & r & ", " & how
    Vote how, "Mts54.CTx"
    Nested = r
End Function

' the state of the context and of the votes
Public Function Flags(ByVal how As String) As String
    Dim c As ObjectContext, s As String, cs As IContextState, b As Boolean, v As tagTransactionVote
    Vote how, "Mts54.CTx"
    Set c = GetObjectContext()
    s = "tx=" & c.IsInTransaction & " info.tx=" & c.ContextInfo.IsInTransaction
    On Error Resume Next
    s = s & " transaction=" & TypeName(c.ContextInfo.GetTransaction)
    If Err.Number Then s = s & " transaction=" & ErrText()
    Err.Clear
    Set cs = c
    If Err.Number Then
        s = s & " IContextState " & ErrText()
    Else
        cs.GetDeactivateOnReturn b
        cs.GetMyTransactionVote v
        s = s & " deactivate=" & b & " vote=" & v
    End If
    Flags = s
End Function

' IContextState: the votes without SetComplete / SetAbort
Public Function State(ByVal done As Boolean, ByVal vote As Long) As String
    Dim cs As IContextState, b As Boolean, v As tagTransactionVote
    Set cs = GetObjectContext()
    cs.SetMyTransactionVote vote
    cs.SetDeactivateOnReturn done
    cs.GetDeactivateOnReturn b
    cs.GetMyTransactionVote v
    State = "deactivate=" & b & " vote=" & v
End Function

' BeginTrans of a connection of the transaction; a row that the program writes, closes, then reads again
Public Function OwnTrans(ByVal csa As String, ByVal k As String) As String
    Dim cn As Object, s As String, rs As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open csa
    On Error Resume Next
    cn.BeginTrans
    If Err.Number Then s = "BeginTrans " & ErrText() Else s = "BeginTrans ok": cn.RollbackTrans
    Err.Clear
    On Error GoTo 0
    cn.Execute "INSERT INTO T (K, V) VALUES ('" & k & "', 2)"
    Set rs = cn.Execute("SELECT COUNT(*) FROM T WHERE K = '" & k & "'")
    s = s & ", seen " & rs.Fields(0).Value
    rs.Close
    cn.Close
    OwnTrans = s
End Function
