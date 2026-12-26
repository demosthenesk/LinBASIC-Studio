Attribute VB_Name = "MNet"
Option Explicit
' Phase 67 part 2 m_net: messages to a queue of this computer named by its network address
' (DIRECT=TCP:<address>\private$\...), so that they travel over MSMQ's own protocol where the computer does that;
' the address comes from the environment (LBMQ_NETADDR), never from the source; the output shows it as <A>.

Dim Addr As String

Function AM(ByVal s As String) As String
    If Len(Addr) > 0 Then s = Replace(s, Addr, "<A>", , , vbTextCompare)
    AM = s
End Function

' a format name of a queue of this computer (all of this test's): DIRECT=TCP:<address> and DIRECT=OS:<name> alike
Function QN(ByVal f As String) As String
    If (UCase$(Left$(f, 11)) = "DIRECT=TCP:" Or UCase$(Left$(f, 10)) = "DIRECT=OS:") And InStr(f, "\") > 0 Then
        QN = "<here>" & Mid$(f, InStr(f, "\"))
    Else
        QN = AM(f)
    End If
End Function

' a received message: its lines (the messages are listed sorted by label: the order of their arrival over the
' network is not the order of sending)
Function Show(m As MSMQMessage) As String
    Dim s As String
    On Error Resume Next
    s = "got " & m.Label & " prio=" & m.Priority & " app=" & m.AppSpecific & " body=" & VS(m.Body) & " len=" & m.BodyLength
    If Err.Number Then s = s & " ! props 1: " & Err.Number: Err.Clear
    s = s & vbCrLf & "  class=" & m.Class & " delivery=" & m.Delivery & " corr=" & Hx(m.CorrelationId) & " id=" & IdMask(m.Id)
    If Err.Number Then s = s & " ! props 2: " & Err.Number: Err.Clear
    s = s & vbCrLf & "  src=" & GuidMask(m.SourceMachineGuid) & " txfirst=" & m.IsFirstInTransaction & " txlast=" & m.IsLastInTransaction & " journal=" & m.Journal & " ack=" & m.Ack
    If Err.Number Then s = s & " ! props 3: " & Err.Number: Err.Clear
    If Not m.DestinationQueueInfo Is Nothing Then s = s & vbCrLf & "  dest=" & QN(m.DestinationQueueInfo.FormatName)
    If Not m.ResponseQueueInfo Is Nothing Then s = s & vbCrLf & "  resp=" & QN(m.ResponseQueueInfo.FormatName)
    If Not m.AdminQueueInfo Is Nothing Then s = s & vbCrLf & "  admin=" & QN(m.AdminQueueInfo.FormatName)
    If Err.Number Then s = s & " ! props 4: " & Err.Number: Err.Clear
    Show = s
End Function

Sub RecvAll(ByVal path As String, ByVal tx As Boolean, ByVal n As Long)
    Dim qi As New MSMQQueueInfo, q As MSMQQueue, m As MSMQMessage, i As Long, j As Long, got As Long, a() As String, t As String
    On Error Resume Next
    qi.PathName = path
    Set q = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open receive " & path
    If q Is Nothing Then Exit Sub
    ReDim a(n)
    For i = 1 To n
        Set m = Nothing
        Set m = q.Receive(Transaction:=IIf(tx, MQ_SINGLE_MESSAGE, MQ_NO_TRANSACTION), WantDestinationQueue:=True, ReceiveTimeout:=IIf(i < n, 15000, 3000))
        Er "receive"
        If m Is Nothing Then Exit For
        got = got + 1
        a(got) = Show(m)
    Next
    For i = 1 To got - 1
        For j = i + 1 To got
            If a(j) < a(i) Then t = a(i): a(i) = a(j): a(j) = t
        Next
    Next
    For i = 1 To got: WriteLog a(i): Next
    WriteLog "received " & got & " from " & path
    q.Close
End Sub

Sub Main()
    Dim qi As New MSMQQueueInfo, qt As New MSMQQueueInfo, q As MSMQQueue, m As MSMQMessage, b() As Byte
    Dim rq As New MSMQQueueInfo, dsp As New MSMQTransactionDispenser, tx As MSMQTransaction, i As Long
    InitLog "c_mq67net"
    Addr = Environ$("LBMQ_NETADDR")
    If Addr = "" Then WriteLog "no LBMQ_NETADDR": Exit Sub
    On Error Resume Next
    DelQ ".\private$\lbn67": DelQ ".\private$\lbn67t": DelQ ".\private$\lbn67r"
    qi.PathName = ".\private$\lbn67": qi.Label = "net": qi.Create
    Er "create"
    qt.PathName = ".\private$\lbn67t": qt.Label = "net tx": qt.Create IsTransactional:=True
    Er "create tx"
    rq.PathName = ".\private$\lbn67r": rq.Label = "net resp": rq.Create
    Er "create resp"
    rq.Refresh

    ' express and recoverable messages, every kind of body, the properties that travel
    qi.FormatName = "DIRECT=TCP:" & Addr & "\private$\lbn67"
    Set q = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open send"
    WriteLog "open send: " & VS(q) & " " & AM(q.QueueInfo.FormatName)
    For i = 1 To 9
        Set m = New MSMQMessage
        m.Label = "n" & i & " " & ChrW$(&H3B5) & ChrW$(&H3BB)
        m.Priority = i Mod 8
        m.AppSpecific = i * 1000 + 7
        Select Case i
        Case 1: m.Body = ChrW$(&H3BA) & ChrW$(&H3B5) & "imeno " & String$(3, "x")
        Case 2: m.Body = CLng(-123456789)
        Case 3: ReDim b(5): b(0) = 0: b(1) = 1: b(2) = 127: b(3) = 128: b(4) = 254: b(5) = 255: m.Body = b
        Case 4: m.Body = CDbl(-1.25)
        Case 5: m.Body = CInt(-7)
        Case 6: m.Body = CCur(12345.6789)
        Case 7: m.Body = DateSerial(2025, 3, 4) + TimeSerial(22, 20, 30)
        Case 8: m.Body = True
        Case 9: m.Body = CSng(0.5)
        End Select
        If i = 2 Then m.Delivery = MQMSG_DELIVERY_RECOVERABLE
        If i = 3 Then ReDim b(19): b(0) = 9: b(19) = 8: m.CorrelationId = b
        If i = 4 Then Set m.ResponseQueueInfo = rq
        If i = 5 Then m.Journal = MQMSG_JOURNAL
        m.Send q
        Er "send " & i
    Next
    q.Close
    ' transactional: one internal transaction of 2 messages, a single message
    qt.FormatName = "DIRECT=TCP:" & Addr & "\private$\lbn67t"
    Set q = qt.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open send tx"
    Set tx = dsp.BeginTransaction
    For i = 1 To 2
        Set m = New MSMQMessage
        m.Label = "t" & i
        m.Body = "tx " & i
        m.Send q, tx
        Er "send tx " & i
    Next
    tx.Commit
    Er "commit"
    Set m = New MSMQMessage
    m.Label = "t3"
    m.Body = CLng(3)
    m.Send q, MQ_SINGLE_MESSAGE
    Er "send single"
    ' the wrong kind: not transactional to a transactional queue, transactional to a plain one (both dropped)
    Set m = New MSMQMessage
    m.Label = "wrong 1"
    m.Send q, MQ_NO_TRANSACTION
    Er "send wrong 1"
    q.Close
    Set q = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Set m = New MSMQMessage
    m.Label = "wrong 2"
    m.Send q, MQ_SINGLE_MESSAGE
    Er "send wrong 2"
    q.Close
    WriteLog "sent"

    RecvAll ".\private$\lbn67", False, 10
    RecvAll ".\private$\lbn67t", True, 4
    DelQ ".\private$\lbn67": DelQ ".\private$\lbn67t": DelQ ".\private$\lbn67r"
    WriteLog "done"
End Sub
