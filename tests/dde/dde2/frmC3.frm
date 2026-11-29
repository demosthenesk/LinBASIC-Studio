VERSION 5.00
Begin VB.Form frmC3
   Caption         =   "Cli3"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Interval        =   1500
      Left            =   3400
      Top             =   900
   End
   Begin VB.TextBox txtOk
      Height          =   315
      Left            =   120
      LinkItem        =   "txtData"
      LinkMode        =   1  'Automatic
      LinkTopic       =   "SrvTitle|T2"
      TabIndex        =   0
      Top             =   120
      Width           =   1500
   End
   Begin VB.TextBox txtBad
      Height          =   315
      Left            =   120
      LinkItem        =   "x"
      LinkMode        =   1  'Automatic
      LinkTopic       =   "NoApp|NoTopic"
      TabIndex        =   1
      Top             =   600
      Width           =   1500
   End
End
Attribute VB_Name = "frmC3"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde2, links of the .frm: one to the server, one to no application

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\cli3.txt" For Append As #f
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

Private Sub Form_Initialize()
    L "init"
End Sub

Private Sub Form_Load()
    L "load [" & txtOk.Text & "] " & txtOk.LinkMode & " [" & txtBad.Text & "] " & txtBad.LinkMode
End Sub

Private Sub Form_Activate()
    L "activate [" & txtOk.Text & "] " & txtOk.LinkMode & " " & txtBad.LinkMode
End Sub

Private Sub txtOk_LinkOpen(Cancel As Integer)
    L "  txtOk linkopen"
End Sub

Private Sub txtBad_LinkOpen(Cancel As Integer)
    L "  txtBad linkopen"
End Sub

Private Sub txtBad_LinkError(LinkErr As Integer)
    L "  txtBad linkerror " & LinkErr
End Sub

Private Sub txtOk_Change()
    L "  txtOk change [" & txtOk.Text & "]"
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    L "timer [" & txtOk.Text & "] " & txtOk.LinkMode & " " & txtBad.LinkMode
    Unload Me
End Sub
