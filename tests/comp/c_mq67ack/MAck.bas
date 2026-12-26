Attribute VB_Name = "MAck"
Option Explicit
' Phase 67 m_ack: acknowledgements to an administration queue (reach queue, receive, receive timeout), the journal of
' a queue, the computer's journal and dead-letter queues, MaxTimeToReceive, a response queue

Dim mg As String

Sub Dump(ByVal what As String, ByVal fmt As String, Optional ByVal recv As Boolean = True)
    Dim qi As New MSMQQueueInfo, q As MSMQQueue, m As MSMQMessage, n As Long
    On Error Resume Next
    qi.FormatName = fmt
    Set q = qi.Open(IIf(recv, MQ_RECEIVE_ACCESS, MQ_PEEK_ACCESS), MQ_DENY_NONE)
    Er what & " open"
    If q Is Nothing Then Exit Sub
    Do
        Set m = Nothing
        If recv Then
            Set m = q.Receive(WantDestinationQueue:=True, ReceiveTimeout:=200)
        ElseIf n = 0 Then
            Set m = q.PeekCurrent(WantDestinationQueue:=True, ReceiveTimeout:=200)
        Else
            Set m = q.PeekNext(WantDestinationQueue:=True, ReceiveTimeout:=200)
        End If
        Er what & " read"
        If m Is Nothing Then Exit Do
        n = n + 1
        WriteLog what & ": label=" & m.Label & " class=" & Hex$(m.Class) & " corr=" & IdMask(m.CorrelationId) & " bodylen=" & m.BodyLength & " body=" & VS(m.Body) & " ack=" & m.Ack & " journal=" & m.Journal
        Er what & " props"
        If Not m.DestinationQueueInfo Is Nothing Then WriteLog "  dest=" & m.DestinationQueueInfo.FormatName
        If Not m.AdminQueueInfo Is Nothing Then WriteLog "  admin=" & m.AdminQueueInfo.FormatName
        If Not m.ResponseQueueInfo Is Nothing Then WriteLog "  resp=" & m.ResponseQueueInfo.FormatName
        Er what & " qinfos"
        If n > 30 Then Exit Do
    Loop
    WriteLog what & ": " & n & " message(s)"
    q.Close
End Sub

Sub Purge(ByVal fmt As String)
    Dim qi As New MSMQQueueInfo, q As MSMQQueue, m As MSMQMessage
    On Error Resume Next
    qi.FormatName = fmt
    Set q = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Do
        Set m = Nothing
        Set m = q.Receive(ReceiveTimeout:=100)
    Loop Until m Is Nothing
    q.Close
    Err.Clear
End Sub

Function Msg(ByVal lbl As String) As MSMQMessage
    Set Msg = New MSMQMessage
    Msg.Label = lbl
    Msg.Body = "body of " & lbl
End Function

Sub Main()
    Dim qi As New MSMQQueueInfo, qa As New MSMQQueueInfo, qs As MSMQQueue, qr As MSMQQueue, m As MSMQMessage, id As Variant
    InitLog "c_mq67ack"
    On Error Resume Next
    DelQ ".\private$\lbq67k"
    DelQ ".\private$\lbq67adm"
    qi.PathName = ".\private$\lbq67k"
    qi.Journal = MQ_JOURNAL
    qi.Create
    qa.PathName = ".\private$\lbq67adm"
    qa.Create
    Er "create"
    Set qs = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Set qr = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)

    ' the computer's GUID (MachineIdOfMachineName is not there in a workgroup): from a message
    Msg("probe").Send qs
    Set m = qr.Receive(ReceiveTimeout:=1000)
    mg = m.SourceMachineGuid
    WriteLog "srcguid len=" & Len(mg) & " last=" & AscW(Right$(mg, 1))
    mg = Left$(mg, 36)
    WriteLog "machine guid: " & GuidMask(mg)
    Dump "journal(probe)", qi.FormatName & ";JOURNAL"
    Purge "MACHINE=" & mg & ";DEADLETTER"
    Purge "MACHINE=" & mg & ";JOURNAL"

    WriteLog "== full reach queue + receive acks"
    Set m = Msg("a1")
    Set m.AdminQueueInfo = qa
    m.Ack = MQMSG_ACKNOWLEDGMENT_FULL_RECEIVE Or MQMSG_ACKNOWLEDGMENT_FULL_REACH_QUEUE
    m.Send qs
    id = m.Id
    Er "send a1"
    WriteLog "a1 id=" & IdMask(id)
    Dump "admin after send", qa.FormatName, False
    Set m = qr.Receive(ReceiveTimeout:=1000)
    WriteLog "received " & m.Label & " admin=" & m.AdminQueueInfo.FormatName & " ack=" & m.Ack
    Dump "admin after receive", qa.FormatName

    WriteLog "== receive timeout, negative ack, dead letter"
    Set m = Msg("t1")
    Set m.AdminQueueInfo = qa
    m.Ack = MQMSG_ACKNOWLEDGMENT_NACK_RECEIVE
    m.Journal = MQMSG_DEADLETTER
    m.MaxTimeToReceive = 1
    m.Send qs
    Er "send t1"
    Set m = Msg("t2")
    m.MaxTimeToReceive = 1
    m.Send qs
    Dim t As Single
    t = Timer
    Do While Timer - t < 2.5: DoEvents: Loop
    Set m = qr.Receive(ReceiveTimeout:=0)
    WriteLog "after 2.5 s: " & VS(m)
    Dump "admin", qa.FormatName
    Dump "deadletter (braces)", "MACHINE={" & mg & "};DEADLETTER"
    Dump "deadletter", "MACHINE=" & mg & ";DEADLETTER"

    WriteLog "== message journal"
    Set m = Msg("j1")
    m.Journal = MQMSG_JOURNAL
    m.Send qs
    Er "send j1"
    Set m = qr.Receive(ReceiveTimeout:=1000)
    Dump "machine journal", "MACHINE=" & mg & ";JOURNAL"
    Dump "queue journal", qi.FormatName & ";JOURNAL"
    Dump "queue journal again", qi.FormatName & ";JOURNAL"

    WriteLog "== response queue, correlation"
    Set m = Msg("req")
    Set m.ResponseQueueInfo = qa
    m.Send qs
    Set m = qr.Receive(ReceiveTimeout:=1000)
    Dim reply As New MSMQMessage, qrs As MSMQQueue
    reply.Label = "reply"
    reply.CorrelationId = m.Id
    Set qrs = m.ResponseQueueInfo.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open response"
    reply.Send qrs
    Er "send reply"
    Dump "response", qa.FormatName
    WriteLog "corr = id: " & (Hx(reply.CorrelationId) = Hx(m.Id))

    WriteLog "== journal formats"
    Set qs = Nothing
    Dim qj As New MSMQQueueInfo, qq As MSMQQueue
    qj.FormatName = qi.FormatName & ";JOURNAL"
    Set qq = qj.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open journal for send"
    qj.Refresh
    Er "refresh journal"
    WriteLog "journal path=" & qj.PathName & " label=" & qj.Label
    qj.FormatName = "MACHINE=" & mg & ";DEADXACT"
    Set qq = qj.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open deadxact"
    Dump "deadxact", qj.FormatName
    qq.Close
    qj.FormatName = "MACHINE=" & mg
    Set qq = qj.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open MACHINE= without suffix"

    qr.Close
    DelQ ".\private$\lbq67k"
    DelQ ".\private$\lbq67adm"
    WriteLog "done"
End Sub
