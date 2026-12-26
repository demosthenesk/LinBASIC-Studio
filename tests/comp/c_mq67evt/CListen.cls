VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "CListen"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public WithEvents Ev As MSMQEvent
Attribute Ev.VB_VarHelpID = -1
Public Mode As Long
Private mq As MSMQQueue, mq2 As MSMQQueue

Public Sub Init(q As MSMQQueue, q2 As MSMQQueue)
    Set Ev = New MSMQEvent
    Set mq = q
    Set mq2 = q2
End Sub

Private Sub Ev_Arrived(ByVal Queue As Object, ByVal Cursor As Long)
    Dim m As MSMQMessage, which As String
    On Error Resume Next
    Fired = Fired + 1
    If Queue Is mq Then which = "q1" Else If Queue Is mq2 Then which = "q2" Else which = "?"
    WriteLog "  Arrived(" & which & ", cursor=" & Cursor & ") typename=" & TypeName(Queue)
    If Cursor = MQMSG_FIRST Then
        Set m = Queue.Receive(ReceiveTimeout:=0)
    Else
        Set m = Queue.PeekCurrent(ReceiveTimeout:=0)
    End If
    Er "in Arrived"
    If Not m Is Nothing Then WriteLog "    message " & m.Label
End Sub

Private Sub Ev_ArrivedError(ByVal Queue As Object, ByVal ErrorCode As Long, ByVal Cursor As Long)
    Fired = Fired + 1
    WriteLog "  ArrivedError(code=" & ErrorCode & " &H" & Hex$(ErrorCode) & ", cursor=" & Cursor & ")"
End Sub
