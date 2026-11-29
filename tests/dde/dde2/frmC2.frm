VERSION 5.00
Begin VB.Form frmC2
   Caption         =   "Cli2"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   5000
   LinkMode        =   1  'Source
   LinkTopic       =   "CT"
   ScaleHeight     =   3000
   ScaleWidth      =   5000
   Begin VB.Timer tmr
      Interval        =   500
      Left            =   4400
      Top             =   2400
   End
   Begin VB.PictureBox picC
      Height          =   600
      Left            =   3400
      ScaleHeight     =   540
      ScaleWidth      =   540
      TabIndex        =   7
      Top             =   120
      Width           =   600
   End
   Begin VB.Label lblC
      Caption         =   "lbl"
      Height          =   315
      Left            =   1700
      TabIndex        =   6
      Top             =   1560
      Width           =   1500
   End
   Begin VB.TextBox txtA
      Height          =   315
      Left            =   120
      TabIndex        =   0
      Text            =   ""
      Top             =   120
      Width           =   1500
   End
   Begin VB.TextBox txtM
      Height          =   315
      Left            =   120
      TabIndex        =   1
      Text            =   ""
      Top             =   600
      Width           =   1500
   End
   Begin VB.TextBox txtN
      Height          =   315
      Left            =   120
      TabIndex        =   2
      Text            =   ""
      Top             =   1080
      Width           =   1500
   End
   Begin VB.TextBox txtX
      Height          =   315
      Left            =   1700
      TabIndex        =   3
      Text            =   ""
      Top             =   120
      Width           =   1500
   End
   Begin VB.TextBox txtSelf
      Height          =   315
      Left            =   1700
      TabIndex        =   4
      Text            =   ""
      Top             =   600
      Width           =   1500
   End
   Begin VB.TextBox txtSrc
      Height          =   315
      Left            =   1700
      TabIndex        =   5
      Text            =   "self"
      Top             =   1080
      Width           =   1500
   End
End
Attribute VB_Name = "frmC2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde2, the client: errors without a link, names of the application (EXEName, Title, case), items of a
' control array, LinkTopic / LinkItem / LinkMode changed on a link, a Label and a PictureBox, LinkOpen Cancel
' of the server, LinkTopic and LinkMode of the server changed, a link to its own form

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

Private Sub Lnk(ByVal what As String, ByVal topic As String, ByVal item As String, ByVal mode As Integer)
    On Error Resume Next
    Dim e As Long
    Err.Clear
    txtX.LinkMode = 0
    txtX.Text = ""
    txtX.LinkTopic = topic
    txtX.LinkItem = item
    txtX.LinkMode = mode
    e = Err.Number
    Err.Clear
    If mode = 2 And e = 0 Then txtX.LinkRequest
    L what & " " & e & " " & Err.Number & " [" & txtX.Text & "] " & txtX.LinkMode
    Err.Clear
End Sub

Private Sub RunTests()
    On Error Resume Next
    txtX.LinkExecute "[x]"
    L "exec0 " & Err.Number & " " & Err.Description
    Err.Clear
    txtX.LinkPoke
    L "poke0 " & Err.Number
    Err.Clear
    txtX.LinkRequest
    L "request0 " & Err.Number
    Err.Clear
    txtX.LinkMode = 4
    L "mode4 " & Err.Number & " " & txtX.LinkMode
    Err.Clear
    txtX.LinkTimeout = 0
    L "timeout0 " & Err.Number & " " & txtX.LinkTimeout
    Err.Clear
    txtX.LinkTimeout = -1
    L "timeout-1 " & Err.Number & " " & txtX.LinkTimeout
    Err.Clear
    txtX.LinkTimeout = 50
    Lnk "title", "SrvTitle|T2", "txtData", 2
    Lnk "exename", "Srv2|T2", "txtData", 2
    Lnk "case", "srvtitle|t2", "TXTDATA", 2
    Lnk "formB", "SrvTitle|B", "txtB", 2
    Lnk "arr", "SrvTitle|T2", "txtArr(1)", 1
    txtM.LinkTopic = "SrvTitle|T2"
    txtM.LinkItem = "txtArr"
    txtM.LinkMode = 2
    L "arrnoidx " & Err.Number & " [" & txtM.Text & "] " & txtM.LinkMode
    Err.Clear
    txtM.LinkMode = 0
    Err.Clear
    txtM.LinkItem = "txtData"
    txtM.LinkMode = 2
    L "manual " & Err.Number & " [" & txtM.Text & "]"
    Err.Clear
    txtM.LinkExecute "[arr]"
    W 300
    L "arrhot [" & txtX.Text & "]"
    Err.Clear
    txtX.LinkMode = 0
    txtA.LinkTopic = "SrvTitle|T2"
    txtA.LinkItem = "txtData"
    txtA.LinkMode = 1
    L "auto " & Err.Number & " [" & txtA.Text & "]"
    Err.Clear
    txtA.Text = ""
    txtA.LinkRequest
    L "autoreq " & Err.Number & " [" & txtA.Text & "]"
    Err.Clear
    txtA.LinkTopic = "SrvTitle|T2"
    L "settopic " & Err.Number & " " & txtA.LinkMode
    Err.Clear
    txtA.LinkItem = "lblData"
    L "setitem " & Err.Number & " " & txtA.LinkMode & " [" & txtA.Text & "]"
    Err.Clear
    W 300
    L "setitem2 [" & txtA.Text & "]"
    txtA.LinkMode = 2
    L "switch " & Err.Number & " " & txtA.LinkMode
    Err.Clear
    txtA.LinkMode = 0
    Err.Clear
    lblC.LinkTopic = "SrvTitle|T2"
    lblC.LinkItem = "lblData"
    lblC.LinkMode = 2
    L "lbl " & Err.Number & " [" & lblC.Caption & "]"
    Err.Clear
    lblC.LinkRequest
    L "lblreq " & Err.Number & " [" & lblC.Caption & "]"
    Err.Clear
    lblC.Caption = "lpoked"
    lblC.LinkPoke
    L "lblpoke " & Err.Number
    Err.Clear
    W 300
    picC.LinkTopic = "SrvTitle|T2"
    picC.LinkItem = "picData"
    picC.LinkMode = 1
    L "pic " & Err.Number & " " & (picC.Picture.Handle <> 0) & " " & picC.Picture.Type & " " & picC.Picture.Width
    Err.Clear
    txtN.LinkTopic = "SrvTitle|T2"
    txtN.LinkItem = "txtData"
    txtN.LinkMode = 3
    L "notify " & Err.Number & " [" & txtN.Text & "]"
    Err.Clear
    txtM.LinkExecute "[crlf]"
    lblC.LinkRequest
    L "crlf " & Err.Number & " " & Len(lblC.Caption) & " " & Asc(Mid$(lblC.Caption, 2, 1))
    Err.Clear
    txtM.LinkExecute "[nosuch]"
    L "badexec " & Err.Number
    Err.Clear
    txtM.LinkExecute "[send]"
    L "send " & Err.Number
    Err.Clear
    W 500
    L "sent " & (picC.Picture.Handle <> 0) & " " & picC.Picture.Width
    txtM.LinkExecute "[cancelopen]"
    Lnk "cancelled", "SrvTitle|T2", "txtData", 2
    txtX.LinkMode = 0
    txtM.LinkExecute "[topic]"
    W 200
    txtM.Text = ""
    txtM.LinkRequest
    L "oldconv " & Err.Number & " [" & txtM.Text & "]"
    Err.Clear
    Lnk "t2", "SrvTitle|T2", "txtData", 2
    Lnk "t3", "SrvTitle|T3", "txtData", 2
    txtX.LinkExecute "[topicback]"
    L "topicback " & Err.Number
    Err.Clear
    W 200
    txtX.LinkRequest
    L "t3after " & Err.Number & " " & txtX.LinkMode
    Err.Clear
    txtX.LinkMode = 0
    Err.Clear
    txtM.LinkMode = 0
    txtM.LinkMode = 2
    L "relink " & Err.Number
    Err.Clear
    txtM.LinkExecute "[mode0]"
    L "mode0 " & Err.Number
    Err.Clear
    W 200
    txtM.LinkRequest
    L "aftermode0 " & Err.Number & " " & txtM.LinkMode
    Err.Clear
    Lnk "newmode0", "SrvTitle|T2", "txtData", 2
    W 1200
    Lnk "restored", "SrvTitle|T2", "txtData", 2
    Lnk "baditem2", "SrvTitle|T2", "nosuch", 2
    txtX.LinkPoke
    L "badpoke " & Err.Number
    Err.Clear
    txtX.LinkRequest
    L "badreq " & Err.Number
    Err.Clear
    txtX.LinkMode = 0
    Err.Clear
    txtSelf.LinkTopic = "Cli2|CT"
    txtSelf.LinkItem = "txtSrc"
    txtSelf.LinkMode = 1
    L "self " & Err.Number & " [" & txtSelf.Text & "]"
    Err.Clear
    txtSrc.Text = "self2"
    W 300
    L "selfhot [" & txtSelf.Text & "]"
    txtSelf.LinkMode = 0
    Err.Clear
    txtM.LinkMode = 0
    txtM.LinkTopic = "SrvTitle|T2"
    txtM.LinkItem = "txtData"
    txtM.LinkMode = 2
    txtM.LinkExecute "[quit]"
    L "quit " & Err.Number
    Err.Clear
    W 1000
    L "end " & txtN.LinkMode & " " & picC.LinkMode & " " & lblC.LinkMode
End Sub

Private Sub Form_LinkOpen(Cancel As Integer)
    L "  form linkopen " & Cancel
End Sub

Private Sub Form_LinkClose()
    L "  form linkclose"
End Sub

Private Sub txtA_Change()
    L "  txtA change [" & txtA.Text & "]"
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

Private Sub txtX_LinkOpen(Cancel As Integer)
    L "  txtX linkopen " & Cancel
End Sub

Private Sub txtX_LinkClose()
    L "  txtX linkclose"
End Sub

Private Sub txtX_LinkError(LinkErr As Integer)
    L "  txtX linkerror " & LinkErr
End Sub

Private Sub txtX_Change()
    L "  txtX change [" & txtX.Text & "]"
End Sub

Private Sub lblC_Change()
    L "  lblC change [" & lblC.Caption & "]"
End Sub

Private Sub lblC_LinkClose()
    L "  lblC linkclose"
End Sub

Private Sub picC_Change()
    L "  picC change " & picC.Picture.Width
End Sub

Private Sub picC_LinkClose()
    L "  picC linkclose"
End Sub

Private Sub txtSelf_Change()
    L "  txtSelf change [" & txtSelf.Text & "]"
End Sub
