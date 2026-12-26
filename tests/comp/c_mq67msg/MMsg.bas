Attribute VB_Name = "MMsg"
Option Explicit
' Phase 67 m_msg: MSMQMessage - its defaults, Body of each type through a queue, the properties sent and received,
' Peek / PeekNext / PeekCurrent / ReceiveCurrent / Reset, priorities, timeouts, WantBody, WantDestinationQueue, errors

Dim qi As MSMQQueueInfo

Sub MsgInfo(ByVal what As String, m As MSMQMessage)
    On Error Resume Next
    WriteLog what & ": label=" & m.Label & " class=" & m.Class & " prio=" & m.Priority & " deliv=" & m.Delivery & " app=" & m.AppSpecific & " ack=" & m.Ack & " journal=" & m.Journal & " trace=" & m.Trace
    Er "props1"
    WriteLog "  bodylen=" & m.BodyLength & " body=" & VS(m.Body)
    Er "body"
    WriteLog "  id=" & IdMask(m.Id) & " corr=" & IdMask(m.CorrelationId) & " srcguid=" & GuidMask(m.SourceMachineGuid)
    Er "ids"
    WriteLog "  reach=" & m.MaxTimeToReachQueue & " recv=" & m.MaxTimeToReceive & " priv=" & m.PrivLevel & " auth=" & m.AuthLevel & " isauth=" & VS(m.IsAuthenticated) & " isauth2=" & VS(m.IsAuthenticated2) & " hash=" & Hex$(m.HashAlgorithm) & " enc=" & Hex$(m.EncryptAlgorithm)
    Er "props2"
    WriteLog "  senttype=" & VarType(m.SentTime) & " sent=" & VS(m.SentTime) & " arrived=" & VS(m.ArrivedTime) & " sidtype=" & m.SenderIdType & " sid=" & IIf(IsArray(m.SenderId), "array", VS(m.SenderId)) & " sver=" & m.SenderVersion & " msgclass=" & m.MsgClass
    Er "props3"
    WriteLog "  dest=" & IIf(m.DestinationQueueInfo Is Nothing, "Nothing", "") & " resp=" & IIf(m.ResponseQueueInfo Is Nothing, "Nothing", "") & " admin=" & IIf(m.AdminQueueInfo Is Nothing, "Nothing", "")
    Er "qinfos"
    If Not m.DestinationQueueInfo Is Nothing Then WriteLog "  dest.fmt=" & m.DestinationQueueInfo.FormatName & " dest.path=" & m.DestinationQueueInfo.PathName
    Er "dest"
    If Not m.ResponseQueueInfo Is Nothing Then WriteLog "  resp.fmt=" & m.ResponseQueueInfo.FormatName
    Er "resp"
    WriteLog "  txid=" & IdMask(m.TransactionId) & " first=" & VS(m.IsFirstInTransaction) & " last=" & VS(m.IsLastInTransaction) & " ext=" & VS(m.Extension) & " conn=" & GuidMask(m.ConnectorTypeGuid)
    Er "props4"
    WriteLog "  lookup=" & VarType(m.LookupId) & " sig=" & VS(m.Signature) & " cert=" & VS(m.SenderCertificate) & " symkey=" & VS(m.DestinationSymmetricKey) & " provtype=" & m.AuthenticationProviderType & " provname=" & m.AuthenticationProviderName
    Er "props5"
End Sub

Sub SendBody(q As MSMQQueue, ByVal lbl As String, b As Variant)
    Dim m As New MSMQMessage
    On Error Resume Next
    m.Label = lbl
    m.Body = b
    Er "body= " & lbl
    WriteLog "send " & lbl & ": bodylen=" & m.BodyLength & " back=" & VS(m.Body)
    Er "back " & lbl
    m.Send q
    Er "send " & lbl
End Sub

Sub Main()
    Dim m As MSMQMessage, q As MSMQQueue, qs As MSMQQueue, qr As MSMQQueue, qp As MSMQQueue, i As Long
    Dim b() As Byte, c As Collection, t As Single, v As Variant
    InitLog "c_mq67msg"
    On Error Resume Next
    DelQ ".\private$\lbq67m"
    DelQ ".\private$\lbq67r"
    Set qi = New MSMQQueueInfo
    qi.PathName = ".\private$\lbq67m"
    qi.Label = "messages"
    qi.Create
    Er "create"
    Dim qri As New MSMQQueueInfo
    qri.PathName = ".\private$\lbq67r"
    qri.Create
    Er "create r"

    Set m = New MSMQMessage
    WriteLog "typename: " & TypeName(m)
    MsgInfo "new message", m

    WriteLog "== property values"
    m.Priority = 8
    Er "priority 8"
    m.Priority = -1
    Er "priority -1"
    m.Delivery = 2
    Er "delivery 2"
    m.Label = String$(249, "a")
    Er "label 249"
    m.Label = String$(250, "a")
    Er "label 250"
    WriteLog "  label len=" & Len(m.Label)
    b = StrConv("12345678901234567890", vbFromUnicode)
    m.CorrelationId = b
    Er "corr 20"
    WriteLog "  corr=" & Hx(m.CorrelationId)
    ReDim b(9)
    m.CorrelationId = b
    Er "corr 10"
    m.CorrelationId = "abc"
    Er "corr string"
    m.Ack = 99
    Er "ack 99"
    m.Journal = 7
    Er "journal 7"
    m.AppSpecific = -5
    Er "app -5"
    m.MaxTimeToReceive = -2
    Er "recv -2"
    WriteLog "  recv=" & m.MaxTimeToReceive
    Set m.ResponseQueueInfo = qri
    Er "set resp"
    WriteLog "  resp is qri=" & (m.ResponseQueueInfo Is qri) & " fmt=" & m.ResponseQueueInfo.FormatName

    WriteLog "== bodies"
    Set qs = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open send"
    SendBody qs, "string", "Hello MSMQ " & ChrW$(&H3B1) & ChrW$(&H3B2)
    SendBody qs, "empty string", ""
    SendBody qs, "integer", CInt(-2)
    SendBody qs, "long", CLng(70000)
    SendBody qs, "single", CSng(1.5)
    SendBody qs, "double", CDbl(-2.25)
    SendBody qs, "currency", CCur(12.3456)
    SendBody qs, "date", DateSerial(2025, 3, 4) + TimeSerial(13, 14, 15)
    SendBody qs, "boolean", True
    SendBody qs, "byte", CByte(200)
    ReDim b(4)
    For i = 0 To 4: b(i) = i * 50: Next
    SendBody qs, "bytes", b
    ReDim b(0 To -1) As Byte
    Erase b
    SendBody qs, "no bytes", b
    SendBody qs, "decimal", CDec(1.25)
    SendBody qs, "variant array", Array(1, 2)
    Dim ia(2) As Integer
    SendBody qs, "integer array", ia
    SendBody qs, "empty", Empty
    SendBody qs, "null", Null
    Set c = New Collection
    SendBody qs, "collection", c
    SendBody qs, "nothing", Nothing
    SendBody qs, "error", CVErr(5)

    WriteLog "== receive the bodies"
    Set qr = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open receive"
    For i = 1 To 40
        Set m = Nothing
        Set m = qr.Receive(ReceiveTimeout:=0)
        Er "receive"
        If m Is Nothing Then Exit For
        WriteLog "got " & m.Label & ": bodylen=" & m.BodyLength & " body=" & VS(m.Body) & " vartype=" & VarType(m.Body)
        Er "got"
    Next
    WriteLog "empty queue: Nothing"

    WriteLog "== all the properties"
    Set m = New MSMQMessage
    m.Label = "props"
    m.Body = "x"
    m.Priority = 6
    m.AppSpecific = 1234
    m.Delivery = MQMSG_DELIVERY_RECOVERABLE
    m.Journal = MQMSG_DEADLETTER
    m.MaxTimeToReceive = 3600
    m.MaxTimeToReachQueue = 1800
    m.Trace = MQMSG_TRACE_NONE
    b = StrConv("EXT", vbFromUnicode)
    m.Extension = b
    Er "extension"
    b = StrConv("ABCDEFGHIJKLMNOPQRST", vbFromUnicode)
    m.CorrelationId = b
    Set m.ResponseQueueInfo = qri
    m.Send qs
    Er "send props"
    MsgInfo "after send", m
    Set m = qr.Peek(ReceiveTimeout:=1000)
    Er "peek props"
    MsgInfo "peeked", m
    WriteLog "  corr=" & Hx(m.CorrelationId) & " ext=" & Hx(m.Extension)
    Set m = qr.Receive(WantDestinationQueue:=True, WantBody:=False, ReceiveTimeout:=1000)
    Er "receive props"
    MsgInfo "received (dest, no body)", m

    WriteLog "== order and cursor"
    For i = 1 To 6
        Set m = New MSMQMessage
        m.Label = "m" & i
        m.Priority = Choose(i, 3, 3, 5, 0, 5, 7)
        m.Send qs
    Next
    Set qp = qi.Open(MQ_PEEK_ACCESS, MQ_DENY_NONE)
    Set m = Nothing
    Set m = qp.PeekNext(ReceiveTimeout:=0)
    Er "fresh handle peeknext"
    WriteLog "fresh handle peeknext: " & VS(m)
    If Not m Is Nothing Then WriteLog "  label " & m.Label
    Set m = Nothing
    Set m = qp.PeekNext(ReceiveTimeout:=0)
    Er "fresh handle peeknext 2"
    If Not m Is Nothing Then WriteLog "  label " & m.Label
    qp.Close
    Set qp = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Set m = Nothing
    Set m = qp.ReceiveCurrent(ReceiveTimeout:=0, WantBody:=False)
    Er "fresh handle receivecurrent"
    If Not m Is Nothing Then WriteLog "fresh handle receivecurrent: " & m.Label: m.Send qs
    qp.Close
    Set m = qr.Peek(ReceiveTimeout:=0)
    WriteLog "peek: " & m.Label
    Set m = qr.PeekCurrent(ReceiveTimeout:=0)
    WriteLog "peekcurrent (first): " & m.Label
    Er "peekcurrent"
    Set m = qr.PeekNext(ReceiveTimeout:=0)
    WriteLog "peeknext: " & m.Label
    Set m = qr.PeekCurrent(ReceiveTimeout:=0)
    WriteLog "peekcurrent: " & m.Label
    Set m = qr.ReceiveCurrent(ReceiveTimeout:=0)
    WriteLog "receivecurrent: " & m.Label
    Set m = qr.PeekCurrent(ReceiveTimeout:=0)
    WriteLog "peekcurrent after receivecurrent: " & m.Label
    Er "pc2"
    Set m = qr.PeekNext(ReceiveTimeout:=0)
    WriteLog "peeknext: " & m.Label
    qr.Reset
    Er "reset"
    Set m = qr.PeekNext(ReceiveTimeout:=0)
    WriteLog "peeknext after reset: " & VS(m) & " " & m.Label
    Er "pn reset"
    qr.Reset
    Set m = qr.PeekCurrent(ReceiveTimeout:=0)
    WriteLog "peekcurrent after reset: " & m.Label
    Set m = qr.ReceiveCurrent(ReceiveTimeout:=0)
    WriteLog "receivecurrent: " & m.Label
    Set qp = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Set m = qp.PeekCurrent(ReceiveTimeout:=0)
    WriteLog "other handle peekcurrent: " & m.Label
    Set m = qr.Receive(ReceiveTimeout:=0)
    WriteLog "receive: " & m.Label
    Set m = qp.PeekCurrent(ReceiveTimeout:=0)
    Er "other handle peekcurrent of a received message"
    Set m = qp.ReceiveCurrent(ReceiveTimeout:=0)
    Er "other handle receivecurrent of a received message"
    Set m = Nothing
    Set m = qp.PeekNext(ReceiveTimeout:=0)
    Er "other handle peeknext"
    WriteLog "  -> " & VS(m)
    If Not m Is Nothing Then WriteLog "  -> label: " & m.Label
    qp.Close
    For i = 1 To 10
        Set m = Nothing
        Set m = qr.PeekNext(ReceiveTimeout:=0)
        Er "walk"
        If m Is Nothing Then Exit For
        WriteLog "walk: " & m.Label
    Next
    Set m = Nothing
    Set m = qr.PeekNext(ReceiveTimeout:=0)
    Er "peeknext at end"
    WriteLog "  at end: " & VS(m)
    Set m = Nothing
    Set m = qr.PeekCurrent(ReceiveTimeout:=0)
    Er "peekcurrent at end"
    WriteLog "  at end: " & VS(m)
    If Not m Is Nothing Then WriteLog "  at end label: " & m.Label
    For i = 1 To 20
        Set m = Nothing
        Set m = qr.Receive(ReceiveTimeout:=0)
        Er "drain"
        If m Is Nothing Then Exit For
        WriteLog "drain: " & m.Label
    Next

    WriteLog "== timeouts"
    t = Timer
    Set m = qr.Receive(ReceiveTimeout:=700)
    Er "receive 700"
    WriteLog "receive 700: " & VS(m) & " waited>=0.6s=" & (Timer - t >= 0.6)
    Set m = Nothing
    Set m = qr.Receive(ReceiveTimeout:="abc")
    Er "receive 'abc'"
    Set m = qr.Receive(ReceiveTimeout:=0, WantBody:=Null)
    Er "wantbody null"

    WriteLog "== access"
    Set m = qs.Receive(ReceiveTimeout:=0)
    Er "receive from a send handle"
    Set m = qs.Peek(ReceiveTimeout:=0)
    Er "peek from a send handle"
    Set m = New MSMQMessage
    m.Label = "x"
    m.Send qr
    Er "send to a receive handle"
    Set qp = qi.Open(MQ_PEEK_ACCESS, MQ_DENY_NONE)
    m.Send qs
    Set m = qp.Receive(ReceiveTimeout:=0)
    Er "receive from a peek handle"
    Set m = qp.Peek(ReceiveTimeout:=0)
    WriteLog "peek handle peek: " & m.Label
    qs.Close
    m.Send qs
    Er "send to a closed queue"
    qr.Close
    Set m = qr.Receive(ReceiveTimeout:=0)
    Er "receive from a closed queue"
    m.Send Nothing
    Er "send to Nothing"
    m.Send qi
    Er "send to a queueinfo"
    m.Send c
    Er "send to a collection"
    qp.Close

    DelQ ".\private$\lbq67m"
    DelQ ".\private$\lbq67r"
    WriteLog "done"
End Sub
