VERSION 5.00
Begin VB.Form frmSrv
   Caption         =   "DdeSrv"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   3500
   LinkMode        =   1  'Source
   LinkTopic       =   "SrvTopic"
   ScaleHeight     =   1500
   ScaleWidth      =   3500
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   300
      Left            =   2800
      Top             =   900
   End
   Begin VB.TextBox txtData
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Text            =   "hello"
      Top             =   120
      Width           =   2000
   End
   Begin VB.Label lblData
      Caption         =   "label"
      Height          =   375
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   2000
   End
End
Attribute VB_Name = "frmSrv"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde1, the server: LinkMode = Source, LinkTopic = SrvTopic; its controls are the items

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\srv.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub Form_Load()
    L "load " & LinkMode & " [" & LinkTopic & "] " & App.EXEName & " " & App.Title
End Sub

Private Sub Form_LinkOpen(Cancel As Integer)
    L "linkopen " & Cancel
End Sub

Private Sub Form_LinkClose()
    L "linkclose"
End Sub

Private Sub Form_LinkError(LinkErr As Integer)
    L "linkerror " & LinkErr
End Sub

Private Sub Form_LinkExecute(CmdStr As String, Cancel As Integer)
    L "execute [" & CmdStr & "] " & Cancel
    Select Case CmdStr
    Case "[set]"
        txtData.Text = "changed"
        lblData.Caption = "label2"
        Cancel = False
    Case "[refuse]"
    Case "[quit]"
        tmr.Enabled = True
        Cancel = False
    Case Else
        Cancel = False
    End Select
End Sub

Private Sub txtData_Change()
    L "change [" & txtData.Text & "]"
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    L "unload [" & txtData.Text & "]"
End Sub
