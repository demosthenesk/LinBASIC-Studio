VERSION 5.00
Begin VB.Form frmCli
   Caption         =   "DdeCli"
   ClientHeight    =   2500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4500
   LinkTopic       =   "CliTopic"
   ScaleHeight     =   2500
   ScaleWidth      =   4500
   Begin VB.Timer tmr
      Interval        =   500
      Left            =   3800
      Top             =   1800
   End
   Begin VB.TextBox txtX
      Height          =   375
      Left            =   2400
      TabIndex        =   3
      Top             =   600
      Width           =   1800
   End
   Begin VB.TextBox txtN
      Height          =   375
      Left            =   120
      TabIndex        =   2
      Top             =   1080
      Width           =   2000
   End
   Begin VB.TextBox txtM
      Height          =   375
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   2000
   End
   Begin VB.TextBox txtA
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2000
   End
   Begin VB.Label lblA
      Height          =   375
      Left            =   2400
      TabIndex        =   4
      Top             =   120
      Width           =   1800
   End
End
Attribute VB_Name = "frmCli"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde1, the client: Automatic (txtA, lblA), Manual (txtM) and Notify (txtN) links to DdeSrv|SrvTopic,
' LinkRequest, LinkPoke, LinkExecute, the errors and the events of the controls

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\cli.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub W(ByVal ms As Long)
    Dim t As Single
    t = Timer
    Do While Timer - t < ms / 1000 And Timer >= t
        DoEvents
    Loop
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    RunTests
    Unload Me
End Sub

Private Sub RunTests()
    On Error Resume Next
    L "start " & txtA.LinkMode & " " & txtA.LinkTimeout & " [" & txtA.LinkTopic & "] [" & txtA.LinkItem & "]"
    txtA.LinkTopic = "DdeSrv|SrvTopic"
    txtA.LinkItem = "txtData"
    txtA.LinkMode = vbLinkAutomatic
    L "auto " & Err.Number & " [" & txtA.Text & "] " & txtA.LinkMode
    Err.Clear
    lblA.LinkTopic = "DdeSrv|SrvTopic"
    lblA.LinkItem = "lblData"
    lblA.LinkMode = vbLinkAutomatic
    L "label " & Err.Number & " [" & lblA.Caption & "]"
    Err.Clear
    txtM.LinkTopic = "DdeSrv|SrvTopic"
    txtM.LinkItem = "txtData"
    txtM.LinkMode = vbLinkManual
    L "manual " & Err.Number & " [" & txtM.Text & "]"
    Err.Clear
    txtM.LinkRequest
    L "request " & Err.Number & " [" & txtM.Text & "]"
    Err.Clear
    txtN.LinkTopic = "DdeSrv|SrvTopic"
    txtN.LinkItem = "txtData"
    txtN.LinkMode = vbLinkNotify
    L "notify " & Err.Number & " [" & txtN.Text & "]"
    Err.Clear
    txtA.LinkExecute "[set]"
    L "exec " & Err.Number
    Err.Clear
    W 700
    L "after [" & txtA.Text & "] [" & lblA.Caption & "] [" & txtM.Text & "] [" & txtN.Text & "]"
    txtN.LinkRequest
    L "notifyreq " & Err.Number & " [" & txtN.Text & "]"
    Err.Clear
    txtM.Text = "poked"
    txtM.LinkPoke
    L "poke " & Err.Number
    Err.Clear
    W 500
    txtM.Text = ""
    txtM.LinkRequest
    L "afterpoke [" & txtM.Text & "] [" & txtA.Text & "]"
    Err.Clear
    txtA.LinkExecute "[refuse]"
    L "refuse " & Err.Number & " " & Err.Description
    Err.Clear
    txtX.LinkTopic = "DdeSrv|SrvTopic"
    txtX.LinkItem = "nosuch"
    txtX.LinkMode = vbLinkAutomatic
    L "baditem " & Err.Number & " " & Err.Description & " " & txtX.LinkMode
    Err.Clear
    txtX.LinkMode = vbLinkNone
    txtX.LinkTopic = "DdeSrv|NoTopic"
    txtX.LinkItem = "txtData"
    txtX.LinkMode = vbLinkAutomatic
    L "badtopic " & Err.Number & " " & Err.Description
    Err.Clear
    txtX.LinkTopic = "NoSuchApp|SrvTopic"
    txtX.LinkMode = vbLinkAutomatic
    L "badapp " & Err.Number & " " & Err.Description
    Err.Clear
    txtX.LinkRequest
    L "nolink " & Err.Number & " " & Err.Description
    Err.Clear
    txtA.LinkMode = vbLinkNone
    L "closed " & Err.Number & " " & txtA.LinkMode
    Err.Clear
    W 300
    txtM.LinkExecute "[quit]"
    L "quit " & Err.Number
    Err.Clear
    W 1000
    txtM.LinkRequest
    L "gone " & Err.Number & " " & Err.Description
    Err.Clear
End Sub

Private Sub txtA_Change()
    L "  txtA change [" & txtA.Text & "]"
End Sub

Private Sub txtA_LinkOpen(Cancel As Integer)
    L "  txtA linkopen " & Cancel
End Sub

Private Sub txtA_LinkClose()
    L "  txtA linkclose"
End Sub

Private Sub txtA_LinkError(LinkErr As Integer)
    L "  txtA linkerror " & LinkErr
End Sub

Private Sub txtM_LinkClose()
    L "  txtM linkclose"
End Sub

Private Sub txtM_LinkError(LinkErr As Integer)
    L "  txtM linkerror " & LinkErr
End Sub

Private Sub txtN_LinkNotify()
    L "  txtN linknotify [" & txtN.Text & "]"
End Sub

Private Sub txtN_LinkClose()
    L "  txtN linkclose"
End Sub

Private Sub txtX_LinkError(LinkErr As Integer)
    L "  txtX linkerror " & LinkErr
End Sub

Private Sub txtX_LinkOpen(Cancel As Integer)
    L "  txtX linkopen " & Cancel
End Sub

Private Sub lblA_Change()
    L "  lblA change [" & lblA.Caption & "]"
End Sub
