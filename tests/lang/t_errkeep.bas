Attribute VB_Name = "ModErrKeep"
Option Explicit
' Err.Raise with arguments left out: what VB6 takes from the Err object that was not cleared
Private ff As Integer

Private Sub W(ByVal s As String)
    Print #ff, s
End Sub

Private Function ES() As String
    Dim s As String
    s = Err.Source
    If s = App.Title Then s = "<app>"
    ES = Err.Number & "|" & s & "|" & Err.Description & "|" & Err.HelpFile & "|" & Err.HelpContext
End Function

Private Sub SetFull()
    On Error Resume Next
    Err.Raise 1234, "MySrc", "MyDesc", "my.hlp", 77
End Sub

Private Sub Div0()
    Dim x As Integer
    x = 1 / 0
End Sub

Private Sub RaiseNum(ByVal n As Long)
    Err.Raise n
End Sub

Private Sub ResNextEnd()
    Dim x As Integer
    On Error Resume Next
    x = 1 / 0
End Sub

Private Sub HandlerEnd()
    Dim x As Integer
    On Error GoTo h
    x = 1 / 0
    Exit Sub
h:
End Sub

Private Sub HandlerExit()
    Dim x As Integer
    On Error GoTo h
    x = 1 / 0
    Exit Sub
h:
    Exit Sub
End Sub

Private Sub HandlerResumeNext()
    Dim x As Integer
    On Error GoTo h
    x = 1 / 0
    W "  after resume next: " & ES()
    Exit Sub
h:
    Resume Next
End Sub

Private Sub NoHandlerSetErr()
    Err.Number = 11
End Sub

Private Sub ReRaise()
    Dim x As Integer
    On Error GoTo h
    x = 1 / 0
    Exit Sub
h:
    Err.Raise Err.Number
End Sub

Private Sub ReRaiseOther()
    On Error GoTo h
    Err.Raise 1234, "MySrc", "MyDesc", "my.hlp", 77
    Exit Sub
h:
    Err.Raise 1001
End Sub

Private Sub ReRaiseObj()
    On Error GoTo h
    Err.Raise 1234, "MySrc", "MyDesc", "my.hlp", 77
    Exit Sub
h:
    Err.Raise vbObjectError + 9
End Sub

Public Sub T_ErrKeep(f As Integer)
    Dim x As Integer, o As Object
    ff = f
    On Error Resume Next
    Err.Clear: Err.Raise 5: W "clean5 " & ES()
    Err.Clear: Err.Raise 1001: W "clean1001 " & ES()
    Err.Clear: Err.Raise vbObjectError + 7: W "cleanobj " & ES()
    Err.Clear: Err.Raise 11: W "clean11 " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 5: W "rt5 " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 1001: W "rt1001 " & ES()
    Err.Clear: x = 1 / 0: Err.Raise vbObjectError + 7: W "rtobj " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 11: W "rt11 " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 6, , "given": W "rtdesc " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 6, "GSrc": W "rtsrc " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 6, , , "g.hlp": W "rthf " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 6, , , , 5: W "rtctx " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 6, , "": W "rtempty " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 6, , , , 0: W "rtctx0 " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 6, "": W "rtsrc0 " & ES()
    Err.Clear: SetFull: W "full " & ES()
    Call SetFull: Err.Raise 5: W "full5 " & ES()
    Call SetFull: Err.Raise 1001: W "full1001 " & ES()
    Call SetFull: Err.Raise vbObjectError + 7: W "fullobj " & ES()
    Call SetFull: Err.Raise 1234: W "full1234 " & ES()
    Call SetFull: Err.Raise 6, , "given": W "fulldesc " & ES()
    Call SetFull: Err.Raise 6, "GSrc": W "fullsrc " & ES()
    Call SetFull: Err.Raise 6, , , "g.hlp": W "fullhf " & ES()
    Call SetFull: Err.Raise 6, , , , 5: W "fullctx " & ES()
    Call SetFull: x = 1 / 0: W "fullrt " & ES()
    Call SetFull: Error 5: W "fullerrorstmt " & ES()
    Call SetFull: Err.Number = 7: W "fullsetnum " & ES()
    Call SetFull: Err.Raise 5: Err.Raise 6: W "full56 " & ES()
    Err.Clear: Err.Description = "pre": Err.Raise 5: W "predesc " & ES()
    Err.Clear: Err.Source = "PSrc": Err.Raise 5: W "presrc " & ES()
    Err.Clear: Err.HelpFile = "p.hlp": Err.Raise 5: W "prehf " & ES()
    Err.Clear: Err.HelpContext = 55: Err.Raise 5: W "prectx " & ES()
    Err.Clear: Err.Number = 11: Err.Raise 5: W "prenum " & ES()
    Err.Clear: Err.Description = "pre": Err.Raise 1001: W "predesc1001 " & ES()
    Err.Clear: Err.Description = "pre": x = 1 / 0: W "predescrt " & ES()
    Call SetFull: Err.Clear: Err.Raise 5: W "clear5 " & ES()
    Call SetFull: On Error Resume Next: Err.Raise 5: W "onresume5 " & ES()
    Call SetFull: Div0: W "div0 " & ES()
    Call Div0: Err.Raise 5: W "div0then5 " & ES()
    Call SetFull: RaiseNum 5: W "sub5 " & ES()
    Call SetFull: RaiseNum 1001: W "sub1001 " & ES()
    Call SetFull: ResNextEnd: W "resnextend " & ES()
    Call SetFull: HandlerEnd: W "handlerend " & ES()
    Call SetFull: HandlerExit: W "handlerexit " & ES()
    Call SetFull: HandlerResumeNext: W "handlerresumenext " & ES()
    Call SetFull: NoHandlerSetErr: W "nohandlerseterr " & ES()
    Err.Clear: ReRaise: W "reraise " & ES()
    Err.Clear: ReRaiseOther: W "reraiseother " & ES()
    Err.Clear: ReRaiseObj: W "reraiseobj " & ES()
    Set o = New CErrK
    Err.Clear: x = o.Fail(1): W "cls1 " & ES()
    x = o.Fail(2): W "cls2 " & ES()
    x = o.Fail(3): W "cls3 " & ES()
    x = o.Fail(4): W "cls4 " & ES()
    x = o.Fail(5): W "cls5 " & ES()
    x = o.Fail(6): W "cls6 " & ES()
    Err.Clear: x = o.Fail(3): W "cls3clean " & ES()
    Err.Clear: x = o.Fail(2): Err.Clear: x = o.Fail(3): W "cls3cleared " & ES()
    Err.Clear: x = o.KeepFail(): W "clskeep " & ES()
    Err.Clear: x = o.HandlerFail(): W "clshandler " & ES()
    On Error GoTo h1
    Err.Raise 1234, "MySrc", "MyDesc", "my.hlp", 77
h1b:
    On Error Resume Next
    W "after goto " & ES()
    Exit Sub
h1:
    W "in h1 " & ES()
    On Error GoTo h2
    Err.Raise 5
    Exit Sub
h2:
    W "in h2 " & ES()
    Resume h1b
End Sub
