VERSION 5.00
Begin VB.Form frmS2
   Caption         =   "Srv2"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   LinkMode        =   1  'Source
   LinkTopic       =   "T2"
   ScaleHeight     =   2400
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   300
      Left            =   3400
      Top             =   1800
   End
   Begin VB.Timer tmrOn
      Enabled         =   0   'False
      Interval        =   600
      Left            =   2900
      Top             =   1800
   End
   Begin VB.PictureBox picData
      AutoRedraw      =   -1  'True
      Height          =   600
      Left            =   2400
      ScaleHeight     =   540
      ScaleWidth      =   540
      TabIndex        =   4
      Top             =   120
      Width           =   600
   End
   Begin VB.TextBox txtData
      Height          =   315
      Left            =   120
      TabIndex        =   0
      Text            =   "hello"
      Top             =   120
      Width           =   1500
   End
   Begin VB.TextBox txtArr
      Height          =   315
      Index           =   0
      Left            =   120
      TabIndex        =   2
      Text            =   "a0"
      Top             =   1080
      Width           =   1500
   End
   Begin VB.TextBox txtArr
      Height          =   315
      Index           =   1
      Left            =   1700
      TabIndex        =   3
      Text            =   "a1"
      Top             =   1080
      Width           =   1500
   End
   Begin VB.Label lblData
      Caption         =   "label"
      Height          =   315
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   1500
   End
End
Attribute VB_Name = "frmS2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde2, the server: items of a control array, a PictureBox, a Label; LinkOpen Cancel, LinkTopic and
' LinkMode changed at run time, LinkSend, a second form with LinkMode 0
Dim cancelNext As Boolean

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\srv.txt" For Append As #f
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

Private Sub Form_Load()
    On Error Resume Next
    picData.Line (0, 0)-(300, 300), vbBlue, BF
    picData.Picture = picData.Image
    Load frmB
    frmB.LinkMode = 1
    L "frmB mode " & Err.Number & " " & frmB.LinkMode
    Err.Clear
    LinkMode = 2
    L "mode2 " & Err.Number & " " & LinkMode
    Err.Clear
    L "load " & LinkMode & " [" & LinkTopic & "] " & App.EXEName & " " & App.Title
End Sub

Private Sub Form_LinkOpen(Cancel As Integer)
    L "linkopen " & Cancel & " " & cancelNext
    If cancelNext Then
        Cancel = True
        cancelNext = False
    End If
End Sub

Private Sub Form_LinkClose()
    L "linkclose"
End Sub

Private Sub Form_LinkError(LinkErr As Integer)
    L "linkerror " & LinkErr
End Sub

Private Sub Form_LinkExecute(CmdStr As String, Cancel As Integer)
    On Error Resume Next
    L "execute [" & CmdStr & "] " & Cancel
    Cancel = False
    Select Case CmdStr
    Case "[cancelopen]"
        cancelNext = True
    Case "[topic]"
        LinkTopic = "T3"
        L "topic " & Err.Number & " " & LinkTopic
    Case "[topicback]"
        LinkTopic = "T2"
        L "topicback " & Err.Number & " " & LinkTopic
    Case "[mode0]"
        LinkMode = 0
        L "mode0 " & Err.Number & " " & LinkMode
        tmrOn.Enabled = True
    Case "[send]"
        picData.Line (0, 0)-(500, 500), vbGreen, BF
        picData.Picture = picData.Image
        picData.LinkSend
        L "send " & Err.Number
    Case "[crlf]"
        lblData.Caption = "a" & vbCrLf & "b"
    Case "[arr]"
        txtArr(1).Text = "a1x"
    Case "[quit]"
        tmr.Enabled = True
    Case Else
        Cancel = True
    End Select
End Sub

Private Sub txtData_Change()
    L "change [" & txtData.Text & "]"
End Sub

Private Sub lblData_Change()
    L "lblchange [" & lblData.Caption & "]"
End Sub

Private Sub txtArr_Change(Index As Integer)
    L "arrchange " & Index & " [" & txtArr(Index).Text & "]"
End Sub

Private Sub picData_Change()
    L "picchange"
End Sub

Private Sub tmrOn_Timer()
    On Error Resume Next
    tmrOn.Enabled = False
    LinkMode = 1
    L "mode1 " & Err.Number & " " & LinkMode
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    Unload frmB
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    L "unload [" & txtData.Text & "]"
End Sub
