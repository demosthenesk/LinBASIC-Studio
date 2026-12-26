Attribute VB_Name = "MEvt"
Option Explicit
' Phase 67 m_evt: MSMQEvent - EnableNotification (MQMSG_FIRST, MQMSG_CURRENT, MQMSG_NEXT, a timeout), Arrived and
' ArrivedError, delivered by DoEvents; one notification each time; two queues on one event object

Public Fired As Long

Sub Pump(ByVal ms As Long)
    Dim t As Single
    t = Timer
    Do While (Timer - t) * 1000 < ms
        DoEvents
    Loop
End Sub

Sub SendL(qi As MSMQQueueInfo, ByVal lbl As String)
    Dim q As MSMQQueue, m As New MSMQMessage
    Set q = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    m.Label = lbl
    m.Send q
    q.Close
End Sub

Sub Main()
    Dim qi As New MSMQQueueInfo, qi2 As New MSMQQueueInfo, q As MSMQQueue, q2 As MSMQQueue, l As New CListen
    Dim m As MSMQMessage
    InitLog "c_mq67evt"
    On Error Resume Next
    DelQ ".\private$\lbq67e"
    DelQ ".\private$\lbq67f"
    qi.PathName = ".\private$\lbq67e"
    qi.Create
    qi2.PathName = ".\private$\lbq67f"
    qi2.Create
    Set q = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Set q2 = qi2.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    l.Init q, q2
    WriteLog "typename: " & TypeName(l.Ev)

    WriteLog "== first, message already there"
    SendL qi, "e1"
    q.EnableNotification l.Ev
    Er "enable"
    WriteLog "before DoEvents: fired=" & Fired
    Pump 1500
    WriteLog "after: fired=" & Fired

    WriteLog "== first, message comes later"
    q.EnableNotification l.Ev, MQMSG_FIRST, 5000
    Pump 300
    WriteLog "nothing yet: fired=" & Fired
    SendL qi, "e2"
    Pump 1500
    WriteLog "after: fired=" & Fired
    SendL qi, "e3"
    Pump 800
    WriteLog "not armed again: fired=" & Fired

    WriteLog "== timeout"
    Set m = q.Receive(ReceiveTimeout:=0)
    WriteLog "drained " & m.Label
    q.EnableNotification l.Ev, MQMSG_FIRST, 500
    Pump 1500
    WriteLog "after: fired=" & Fired

    WriteLog "== current / next"
    SendL qi, "n1"
    SendL qi, "n2"
    SendL qi, "n3"
    q.EnableNotification l.Ev, MQMSG_CURRENT, 1000
    Pump 800
    q.EnableNotification l.Ev, MQMSG_NEXT, 1000
    Pump 800
    q.EnableNotification l.Ev, MQMSG_NEXT, 1000
    Pump 800
    q.EnableNotification l.Ev, MQMSG_NEXT, 600
    Pump 1200
    WriteLog "after: fired=" & Fired

    WriteLog "== two queues, one event"
    l.Mode = 1
    q.EnableNotification l.Ev, MQMSG_FIRST, 3000
    q2.EnableNotification l.Ev, MQMSG_FIRST, 3000
    SendL qi2, "f1"
    Pump 1000
    SendL qi, "e4"
    Pump 1000
    WriteLog "after: fired=" & Fired

    WriteLog "== bad arguments"
    q.EnableNotification Nothing
    Er "enable Nothing"
    q.EnableNotification l.Ev, 5
    Er "enable cursor 5"
    q.EnableNotification l.Ev, MQMSG_FIRST, -7
    Er "enable timeout -7"
    Dim qs As MSMQQueue
    Set qs = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    qs.EnableNotification l.Ev
    Er "enable on a send handle"
    qs.Close

    WriteLog "== close while armed"
    q.EnableNotification l.Ev, MQMSG_FIRST, 1000
    q.Close
    Er "close armed"
    SendL qi, "e5"
    Pump 1500
    WriteLog "after: fired=" & Fired

    q2.Close
    DelQ ".\private$\lbq67e"
    DelQ ".\private$\lbq67f"
    WriteLog "done"
End Sub
