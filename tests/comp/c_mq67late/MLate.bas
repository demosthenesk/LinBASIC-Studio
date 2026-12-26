Attribute VB_Name = "MLate"
Option Explicit
' Phase 67 m_late: the classes by their ProgIDs (CreateObject) and late binding (As Object), named arguments,
' TypeName, TypeOf; MSMQApplication's members on a workgroup computer; MSMQManagement

Sub Main()
    Dim qi As Object, q As Object, m As Object, app As Object, mg As Object, v As Variant, i As Long, p As Variant
    InitLog "c_mq67late"
    On Error Resume Next
    For Each p In Array("MSMQ.MSMQQueueInfo", "MSMQ.MSMQQueueInfo.1", "MSMQ.MSMQMessage", "MSMQ.MSMQQuery", "MSMQ.MSMQEvent", "MSMQ.MSMQQueue", "MSMQ.MSMQQueueInfos", "MSMQ.MSMQTransaction", "MSMQ.MSMQTransactionDispenser", "MSMQ.MSMQCoordinatedTransactionDispenser", "MSMQ.MSMQApplication", "MSMQ.MSMQManagement", "MSMQ.MSMQQueueManagement", "MSMQ.MSMQOutgoingQueueManagement", "MSMQ.MSMQDestination", "MSMQ.MSMQCollection")
        Set v = Nothing
        Set v = CreateObject(p)
        Er "CreateObject " & p
        If IsObject(v) Then If Not v Is Nothing Then WriteLog p & ": " & TypeName(v)
    Next
    DelQ ".\private$\lbq67l"
    Set qi = CreateObject("MSMQ.MSMQQueueInfo")
    qi.PathName = ".\private$\lbq67l"
    qi.Label = "late"
    qi.Create IsTransactional:=False, IsWorldReadable:=False
    Er "create"
    WriteLog "typeof MSMQQueueInfo=" & (TypeOf qi Is MSMQQueueInfo) & " IMSMQQueueInfo=" & (TypeOf qi Is IMSMQQueueInfo) & " IMSMQQueueInfo3=" & (TypeOf qi Is IMSMQQueueInfo3) & " MSMQMessage=" & (TypeOf qi Is MSMQMessage)
    Set q = qi.Open(Access:=MQ_SEND_ACCESS, ShareMode:=MQ_DENY_NONE)
    Er "open named"
    Set m = CreateObject("MSMQ.MSMQMessage")
    m.Label = "l1"
    m.Body = 42
    m.Send DestinationQueue:=q
    Er "send named"
    m.Send q, Transaction:=MQ_NO_TRANSACTION
    Er "send named tx"
    q.Close
    Set q = qi.Open(MQ_RECEIVE_ACCESS, 0)
    Set m = q.Receive(ReceiveTimeout:=500, WantBody:=True)
    Er "receive named"
    WriteLog "got " & m.Label & " " & VS(m.Body) & " default member=" & VS(m)
    Set m = q.Receive(Bogus:=1)
    Er "receive bogus named"
    Set m = q.Receive(0, False, True, 500)
    Er "receive positional"
    WriteLog "got " & m.Label
    WriteLog "q default member: " & (q = q.Handle)
    Er "q default"
    q.Close

    Set app = CreateObject("MSMQ.MSMQApplication")
    WriteLog "app: version " & app.MSMQVersionMajor & "." & app.MSMQVersionMinor & " build>0=" & (app.MSMQVersionBuild > 0) & " ds=" & VS(app.IsDsEnabled) & " connected=" & VS(app.IsConnected) & " machine=" & app.Machine
    Er "app props"
    v = app.PrivateQueues
    Er "PrivateQueues"
    WriteLog "private queues: " & TypeName(v)
    For i = LBound(v) To UBound(v)
        If InStr(1, v(i), "lbq67l", vbTextCompare) > 0 Then WriteLog "  " & v(i)
    Next
    v = app.ActiveQueues
    Er "ActiveQueues"
    WriteLog "active queues: " & TypeName(v)
    v = app.BytesInAllQueues
    Er "BytesInAllQueues"
    WriteLog "bytes: " & TypeName(v)
    WriteLog "dss=" & app.DirectoryServiceServer
    Er "DirectoryServiceServer"
    WriteLog "name of id=" & app.MachineNameOfMachineId("{00000000-0000-0000-0000-000000000001}")
    Er "MachineNameOfMachineId"
    app.Connect
    Er "Connect"
    app.Tidy
    Er "Tidy"
    app.RegisterCertificate
    Er "RegisterCertificate"

    Set mg = CreateObject("MSMQ.MSMQManagement")
    WriteLog "mgmt count before init=" & mg.MessageCount
    Er "count before init"
    mg.Init PathName:=".\private$\lbq67l"
    Er "init"
    WriteLog "mgmt: count=" & mg.MessageCount & " type=" & mg.QueueType & " local=" & VS(mg.IsLocal) & " tx=" & mg.TransactionalStatus & " foreign=" & mg.ForeignStatus & " bytes=" & VS(mg.BytesInQueue) & " fmt=" & mg.FormatName
    Er "mgmt props"
    Set mg = CreateObject("MSMQ.MSMQQueueManagement")
    mg.Init FormatName:=qi.FormatName
    WriteLog "qmgmt: count=" & mg.MessageCount & " jcount=" & mg.JournalMessageCount & " jbytes=" & VS(mg.BytesInJournal)
    Er "qmgmt"
    DelQ ".\private$\lbq67l"
    WriteLog "done"
End Sub
