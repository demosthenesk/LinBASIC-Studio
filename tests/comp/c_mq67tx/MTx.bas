Attribute VB_Name = "MTx"
Option Explicit
' Phase 67 m_tx: transactional queues - MQ_SINGLE_MESSAGE, MQ_NO_TRANSACTION, MSMQTransactionDispenser (commit,
' abort, receive in a transaction), IsFirstInTransaction / IsLastInTransaction / TransactionId, the errors

Dim qtx As MSMQQueueInfo, qnt As MSMQQueueInfo

Sub Count(ByVal what As String, qi As MSMQQueueInfo)
    Dim q As MSMQQueue, m As MSMQMessage, s As String, n As Long
    On Error Resume Next
    Set q = qi.Open(MQ_PEEK_ACCESS, MQ_DENY_NONE)
    Set m = q.PeekCurrent(ReceiveTimeout:=0)
    Do While Not m Is Nothing
        n = n + 1
        s = s & " " & m.Label
        Set m = Nothing
        Set m = q.PeekNext(ReceiveTimeout:=0)
        If n > 20 Then Exit Do
    Loop
    Er "count"
    q.Close
    WriteLog what & ": " & n & s
End Sub

Function Msg(ByVal lbl As String) As MSMQMessage
    Set Msg = New MSMQMessage
    Msg.Label = lbl
    Msg.Body = lbl
End Function

Sub Main()
    Dim q As MSMQQueue, qn As MSMQQueue, qr As MSMQQueue, m As MSMQMessage, d As MSMQTransactionDispenser
    Dim t As MSMQTransaction, t2 As MSMQTransaction, i As Long
    InitLog "c_mq67tx"
    On Error Resume Next
    DelQ ".\private$\lbq67t"
    DelQ ".\private$\lbq67n"
    Set qtx = New MSMQQueueInfo
    qtx.PathName = ".\private$\lbq67t"
    qtx.Create IsTransactional:=True
    Er "create tx"
    Set qnt = New MSMQQueueInfo
    qnt.PathName = ".\private$\lbq67n"
    qnt.Create
    Er "create non-tx"
    Set q = qtx.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Set qn = qnt.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)

    WriteLog "== sends without a dispenser"
    Msg("tx default").Send q
    Er "tx queue, no Transaction argument"
    Msg("tx none").Send q, MQ_NO_TRANSACTION
    Er "tx queue, MQ_NO_TRANSACTION"
    Msg("tx single").Send q, MQ_SINGLE_MESSAGE
    Er "tx queue, MQ_SINGLE_MESSAGE"
    Msg("tx mts").Send q, MQ_MTS_TRANSACTION
    Er "tx queue, MQ_MTS_TRANSACTION"
    Msg("tx xa").Send q, MQ_XA_TRANSACTION
    Er "tx queue, MQ_XA_TRANSACTION"
    Msg("tx 7").Send q, 7
    Er "tx queue, 7"
    Msg("tx str").Send q, "abc"
    Er "tx queue, 'abc'"
    Msg("nt default").Send qn
    Er "non-tx queue, no argument"
    Msg("nt single").Send qn, MQ_SINGLE_MESSAGE
    Er "non-tx queue, MQ_SINGLE_MESSAGE"
    Count "tx queue", qtx
    Count "non-tx queue", qnt

    WriteLog "== dispenser"
    Set d = New MSMQTransactionDispenser
    WriteLog "typename: " & TypeName(d)
    Set t = d.BeginTransaction
    Er "begin"
    WriteLog "typename: " & TypeName(t) & " transaction<>0=" & (t.Transaction <> 0)
    Er "t.Transaction"
    Msg("a1").Send q, t
    Msg("a2").Send q, t
    Er "send a1 a2"
    Count "before abort", qtx
    t.Abort
    Er "abort"
    Count "after abort", qtx
    t.Commit
    Er "commit after abort"
    t.Abort
    Er "abort again"
    Msg("a3").Send q, t
    Er "send in an ended transaction"

    Set t = d.BeginTransaction
    Msg("c1").Send q, t
    Msg("c2").Send q, t
    Msg("c3").Send q, t
    Msg("nt in tx").Send qn, t
    Er "non-tx queue in a transaction"
    t.Commit
    Er "commit"
    Count "after commit", qtx
    t.Commit
    Er "commit again"

    WriteLog "== two transactions"
    Set t = d.BeginTransaction
    Set t2 = d.BeginTransaction
    Msg("x1").Send q, t
    Msg("y1").Send q, t2
    Msg("x2").Send q, t
    t2.Commit
    t.Commit
    Er "commits"
    Count "x/y", qtx

    WriteLog "== receive"
    Set qr = qtx.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Set m = qr.Peek(ReceiveTimeout:=0)
    WriteLog "first: " & m.Label & " first=" & VS(m.IsFirstInTransaction) & " last=" & VS(m.IsLastInTransaction) & " first2=" & VS(m.IsFirstInTransaction2) & " txid=" & IdMask(m.TransactionId)
    Set m = qr.Receive(ReceiveTimeout:=0)
    Er "receive with no Transaction argument"
    WriteLog "received: " & VS(m)
    If Not m Is Nothing Then WriteLog "  " & m.Label
    Set m = qr.Receive(Transaction:=MQ_NO_TRANSACTION, ReceiveTimeout:=0)
    Er "receive MQ_NO_TRANSACTION"
    If Not m Is Nothing Then WriteLog "  " & m.Label
    Set m = qr.Receive(Transaction:=MQ_SINGLE_MESSAGE, ReceiveTimeout:=0)
    Er "receive MQ_SINGLE_MESSAGE"
    If Not m Is Nothing Then WriteLog "  " & m.Label & " first=" & m.IsFirstInTransaction & " last=" & m.IsLastInTransaction
    Count "left", qtx
    Set t = d.BeginTransaction
    Set m = qr.Receive(Transaction:=t, ReceiveTimeout:=0)
    Er "receive in t"
    WriteLog "  in t: " & m.Label & " first=" & m.IsFirstInTransaction & " last=" & m.IsLastInTransaction
    Set m = qr.Receive(Transaction:=t, ReceiveTimeout:=0)
    WriteLog "  in t: " & m.Label & " first=" & m.IsFirstInTransaction & " last=" & m.IsLastInTransaction
    Count "during t", qtx
    t.Abort
    Count "after abort", qtx
    Set t = d.BeginTransaction
    For i = 1 To 3
        Set m = Nothing
        Set m = qr.Receive(Transaction:=t, ReceiveTimeout:=0)
        If Not m Is Nothing Then WriteLog "  in t: " & m.Label & " first=" & m.IsFirstInTransaction & " last=" & m.IsLastInTransaction
    Next
    t.Commit
    Er "commit receives"
    Count "after commit", qtx
    Set t = d.BeginTransaction
    Set m = qr.PeekCurrent(ReceiveTimeout:=0)
    Set m = qr.ReceiveCurrent(Transaction:=t, ReceiveTimeout:=0)
    Er "receivecurrent in t"
    If Not m Is Nothing Then WriteLog "  current in t: " & m.Label
    t.Abort

    WriteLog "== non-transactional queue"
    Set qr = qnt.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Set t = d.BeginTransaction
    Set m = qr.Receive(Transaction:=t, ReceiveTimeout:=0)
    Er "receive from non-tx in t"
    Set m = qr.Receive(Transaction:=MQ_SINGLE_MESSAGE, ReceiveTimeout:=0)
    Er "receive from non-tx single"
    If Not m Is Nothing Then WriteLog "  " & m.Label & " txid=" & IdMask(m.TransactionId) & " first=" & m.IsFirstInTransaction
    t.Abort

    WriteLog "== coordinated dispenser"
    Dim cd As New MSMQCoordinatedTransactionDispenser
    WriteLog "typename: " & TypeName(cd)
    Set t = cd.BeginTransaction
    Er "coordinated begin"
    If Not t Is Nothing Then
        Msg("dtc1").Send q, t
        Er "dtc send"
        t.Commit
        Er "dtc commit"
        Count "after dtc commit", qtx
    End If

    qr.Close
    q.Close
    qn.Close
    DelQ ".\private$\lbq67t"
    DelQ ".\private$\lbq67n"
    WriteLog "done"
End Sub
