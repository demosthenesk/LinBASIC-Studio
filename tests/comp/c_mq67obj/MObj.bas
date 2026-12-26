Attribute VB_Name = "MObj"
Option Explicit
' Phase 67 m_obj: Body = an object of a Persistable class of an ActiveX DLL (MqObj67.CPoint): when it is saved,
' what comes back, BodyLength; a class that is not persistable; a Recordset of ADO

Sub Main()
    Dim qi As New MSMQQueueInfo, qs As MSMQQueue, qr As MSMQQueue, m As MSMQMessage, p As Object, b As Variant, i As Long
    InitLog "c_mq67obj"
    On Error Resume Next
    DelQ ".\private$\lbq67o"
    qi.PathName = ".\private$\lbq67o"
    qi.Create
    Set qs = qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Set qr = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)

    Set p = CreateObject("MqObj67.CPoint")
    Er "create CPoint"
    p.X = 7: p.Y = 2.5: p.Name = "first point"
    WriteLog "log before: " & p.Log
    Set m = New MSMQMessage
    m.Label = "point"
    m.Body = p
    Er "body = point"
    WriteLog "log after Body=: " & p.Log & " bodylen=" & m.BodyLength & " body is p=" & (m.Body Is p)
    p.X = 99
    p.Name = "changed after Body="
    m.Send qs
    Er "send"
    WriteLog "log after send: " & p.Log

    Set m = qr.Receive(ReceiveTimeout:=1000)
    Er "receive"
    WriteLog "got " & m.Label & " bodylen=" & m.BodyLength & " vartype=" & VarType(m.Body) & " typename=" & TypeName(m.Body)
    Set p = m.Body
    Er "set p = body"
    WriteLog "  X=" & p.X & " Y=" & p.Y & " Name=" & p.Name & " log=" & p.Log
    Set p = m.Body
    WriteLog "  again: log=" & p.Log & " same=" & (m.Body Is m.Body)

    Set p = CreateObject("MqObj67.CPlain")
    Set m = New MSMQMessage
    m.Body = p
    Er "body = not persistable"
    WriteLog "  bodylen=" & m.BodyLength

    Dim rs As Object
    Set rs = CreateObject("ADODB.Recordset")
    rs.Fields.Append "id", 3
    rs.Fields.Append "nm", 200, 10
    rs.Open
    rs.AddNew: rs!id = 1: rs!nm = "one": rs.Update
    rs.AddNew: rs!id = 2: rs!nm = "two": rs.Update
    Set m = New MSMQMessage
    m.Label = "recordset"
    m.Body = rs
    Er "body = recordset"
    WriteLog "recordset bodylen>0=" & (m.BodyLength > 0)
    m.Send qs
    Set m = qr.Receive(ReceiveTimeout:=1000)
    Set rs = m.Body
    Er "recordset back"
    WriteLog "recordset back: " & TypeName(rs) & " count=" & rs.RecordCount
    rs.MoveFirst
    Do While Not rs.EOF
        WriteLog "  " & rs!id & " " & rs!nm
        rs.MoveNext
    Loop
    Er "rs"
    qr.Close
    qs.Close
    DelQ ".\private$\lbq67o"
    WriteLog "done"
End Sub
