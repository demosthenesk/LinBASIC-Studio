Attribute VB_Name = "MBasic"
Option Explicit
' Phase 67 m_basic: MSMQQueueInfo (defaults, Create, properties, Refresh, Update, Delete), Open (access, share),
' MSMQQueue's properties, path names and format names, public queues and LookupQueue on a workgroup computer, errors

Sub QiInfo(ByVal what As String, qi As MSMQQueueInfo)
    On Error Resume Next
    WriteLog what & ": path=" & qi.PathName & " fmt=" & qi.FormatName & " label=" & qi.Label
    Er "path/fmt/label"
    WriteLog "  trans=" & VS(qi.IsTransactional) & " trans2=" & VS(qi.IsTransactional2) & " wr=" & VS(qi.IsWorldReadable) & " wr2=" & VS(qi.IsWorldReadable2)
    Er "trans/wr"
    WriteLog "  journal=" & VS(qi.Journal) & " quota=" & VS(qi.Quota) & " jquota=" & VS(qi.JournalQuota) & " priv=" & VS(qi.PrivLevel) & " auth=" & VS(qi.Authenticate)
    Er "journal..."
    WriteLog "  guid=" & GuidMask(qi.QueueGuid) & " stype=" & GuidMask(qi.ServiceTypeGuid) & " ctime=" & VS(qi.CreateTime) & " mtime=" & VS(qi.ModifyTime)
    Er "guid/times"
    WriteLog "  dns=" & qi.PathNameDNS
    Er "dns"
    WriteLog "  mcast=" & qi.MulticastAddress
    Er "mcast"
    WriteLog "  adspath=" & qi.ADsPath
    Er "adspath"
End Sub

Sub QInfo(ByVal what As String, q As MSMQQueue)
    On Error Resume Next
    WriteLog what & ": access=" & q.Access & " share=" & q.ShareMode & " isopen=" & VS(q.IsOpen) & " isopen2=" & VS(q.IsOpen2) & " handle<>0=" & (q.Handle <> 0)
    Er "queue props"
    WriteLog "  qinfo.path=" & q.QueueInfo.PathName & " qinfo.fmt=" & q.QueueInfo.FormatName & " same=" & (q.QueueInfo Is q.QueueInfo)
    Er "queue.qinfo"
End Sub

Sub Main()
    Dim qi As MSMQQueueInfo, qi2 As MSMQQueueInfo, q As MSMQQueue, q2 As MSMQQueue, qq As MSMQQuery, qis As MSMQQueueInfos
    InitLog "c_mq67basic"
    On Error Resume Next
    DelQ ".\private$\lbq67a"
    DelQ ".\private$\lbq67b"

    Set qi = New MSMQQueueInfo
    WriteLog "typename: " & TypeName(qi)
    QiInfo "new", qi

    WriteLog "== create without a path"
    qi.Create
    Er "create no path"
    qi.Open MQ_SEND_ACCESS, MQ_DENY_NONE
    Er "open no path"

    WriteLog "== bad path names"
    qi.PathName = "lbq67a"
    Er "set path"
    qi.Create
    Er "create 'lbq67a'"
    qi.PathName = ".\private$\"
    qi.Create
    Er "create '.\private$\'"
    qi.PathName = ".\private$\a\b"
    qi.Create
    Er "create a\b"

    WriteLog "== public queue (workgroup)"
    qi.PathName = ".\lbq67pub"
    qi.Create
    Er "create public"

    WriteLog "== create private"
    Set qi = New MSMQQueueInfo
    qi.PathName = ".\private$\lbq67a"
    qi.Label = "Queue A"
    qi.Create
    Er "create"
    QiInfo "after create", qi
    qi.Create
    Er "create again"

    Set qi2 = New MSMQQueueInfo
    qi2.PathName = ".\PRIVATE$\LBQ67A"
    qi2.Refresh
    Er "refresh by other case"
    QiInfo "refreshed", qi2

    Set qi2 = New MSMQQueueInfo
    qi2.FormatName = qi.FormatName
    qi2.Refresh
    Er "refresh by format"
    QiInfo "by format", qi2

    Set qi2 = New MSMQQueueInfo
    qi2.FormatName = "DIRECT=OS:.\private$\lbq67a"
    qi2.Refresh
    Er "refresh direct ."
    WriteLog "direct . label=" & qi2.Label
    qi2.FormatName = "DIRECT=OS:" & MachName & "\private$\lbq67a"
    qi2.Refresh
    Er "refresh direct name"
    WriteLog "direct name label=" & qi2.Label & " path=" & qi2.PathName

    WriteLog "== update"
    qi.Label = "Queue A2"
    qi.Journal = MQ_JOURNAL
    qi.Quota = 1000
    qi.BasePriority = 5
    qi.JournalQuota = 2000
    qi.PrivLevel = MQ_PRIV_LEVEL_NONE
    qi.Authenticate = MQ_AUTHENTICATE_NONE
    qi.Update
    Er "update"
    Set qi2 = New MSMQQueueInfo
    qi2.PathName = ".\private$\lbq67a"
    qi2.Refresh
    QiInfo "after update", qi2
    qi.BasePriority = 40000
    Er "basepriority 40000"
    qi.Label = String$(124, "L")
    qi.Update
    Er "update label 124"
    qi.Label = String$(125, "L")
    qi.Update
    Er "update long label"
    qi.Refresh

    WriteLog "== transactional"
    Set qi = New MSMQQueueInfo
    qi.PathName = ".\private$\lbq67b"
    qi.Create IsTransactional:=True, IsWorldReadable:=True
    Er "create tx"
    QiInfo "tx", qi

    WriteLog "== open"
    Set qi = New MSMQQueueInfo
    qi.PathName = ".\private$\lbq67a"
    Set q = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open send"
    WriteLog "typename: " & TypeName(q)
    QInfo "send", q
    q.Close
    Er "close"
    QInfo "closed", q
    q.Close
    Er "close again"
    Set q = qi.Open(MQ_PEEK_ACCESS, MQ_DENY_NONE)
    Er "open peek"
    QInfo "peek", q
    q.Close
    Set q = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_RECEIVE_SHARE)
    Er "open receive deny"
    QInfo "receive deny", q
    Set q2 = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open receive while denied"
    Set q2 = qi.Open(MQ_PEEK_ACCESS, MQ_DENY_NONE)
    Er "open peek while denied"
    Set q2 = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open send while denied"
    q.Close
    Set q = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Set q2 = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_RECEIVE_SHARE)
    Er "open deny while open"
    q.Close
    Set q = qi.Open(MQ_SEND_ACCESS, MQ_DENY_RECEIVE_SHARE)
    Er "open send deny"
    Set q = qi.Open(3, MQ_DENY_NONE)
    Er "open access 3"
    Set q = qi.Open(0, MQ_DENY_NONE)
    Er "open access 0"
    Set q = qi.Open(MQ_RECEIVE_ACCESS Or MQ_ADMIN_ACCESS, MQ_DENY_NONE)
    Er "open receive+admin"
    QInfo "receive+admin", q
    Set q = qi.Open(MQ_RECEIVE_ACCESS, 5)
    Er "open share 5"

    WriteLog "== missing queues"
    Set qi2 = New MSMQQueueInfo
    qi2.PathName = ".\private$\lbq67none"
    Set q = qi2.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open send missing"
    Set q = qi2.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open receive missing"
    qi2.Refresh
    Er "refresh missing"
    qi2.Delete
    Er "delete missing"
    qi2.FormatName = "DIRECT=OS:.\private$\lbq67none"
    Set q = qi2.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open send direct missing"
    If Not q Is Nothing Then WriteLog "  isopen=" & q.IsOpen
    Set q = qi2.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open receive direct missing"
    qi2.FormatName = "BOGUS=1"
    Set q = qi2.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open bad format"
    qi2.FormatName = "PUBLIC=" & MachGuid
    Set q = qi2.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Er "open public format"

    WriteLog "== query (workgroup)"
    Set qq = New MSMQQuery
    WriteLog "typename: " & TypeName(qq)
    Set qis = qq.LookupQueue(Label:="Queue A")
    Er "lookup label"
    If Not qis Is Nothing Then
        qis.Reset
        Set qi2 = qis.Next
        Er "next"
        WriteLog "  first: " & VS(qi2)
    End If

    WriteLog "== delete"
    Set qi = New MSMQQueueInfo
    qi.PathName = ".\private$\lbq67a"
    Set q = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    qi.Delete
    Er "delete while open"
    q.Reset
    Er "reset after delete"
    Set q2 = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Er "open after delete"
    q.Close
    QiInfo "deleted", qi
    qi.Delete
    Er "delete again"
    DelQ ".\private$\lbq67b"
    WriteLog "done"
End Sub
