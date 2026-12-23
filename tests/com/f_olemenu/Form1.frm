VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "OleMenu1"
   ClientHeight    =   4800
   ClientLeft      =   60
   ClientTop       =   630
   ClientWidth     =   6600
   LinkTopic       =   "Form1"
   ScaleHeight     =   4800
   ScaleWidth      =   6600
   StartUpPosition =   3  'Windows Default
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   120
      TabIndex        =   1
      Text            =   "Text1"
      Top             =   4320
      Width           =   2175
   End
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   1000
      Left            =   6000
      Top             =   4320
   End
   Begin VB.OLE OLE1 
      Height          =   3975
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   6255
   End
   Begin VB.Menu mnuFile 
      Caption         =   "&File"
      NegotiatePosition=   1  'Left
      Begin VB.Menu mnuNew 
         Caption         =   "&New"
         Shortcut        =   ^N
      End
      Begin VB.Menu mnuExit 
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu mnuEdit 
      Caption         =   "&Edit"
      NegotiatePosition=   0  'None
      Begin VB.Menu mnuCut 
         Caption         =   "Cu&t"
         Shortcut        =   ^X
      End
   End
   Begin VB.Menu mnuTools 
      Caption         =   "&Tools"
      NegotiatePosition=   2  'Middle
      Begin VB.Menu mnuOpt 
         Caption         =   "&Options"
         Shortcut        =   ^{F1}
      End
      Begin VB.Menu mnuChk 
         Caption         =   "&Checked"
         Checked         =   -1  'True
      End
      Begin VB.Menu mnuDis 
         Caption         =   "&Disabled"
         Enabled         =   0   'False
      End
   End
   Begin VB.Menu mnuHid 
      Caption         =   "H&idden"
      Visible         =   0   'False
      NegotiatePosition=   2  'Middle
      Begin VB.Menu mnuHidX 
         Caption         =   "x"
      End
   End
   Begin VB.Menu mnuHelp 
      Caption         =   "&Help"
      NegotiatePosition=   3  'Right
      Begin VB.Menu mnuAbout 
         Caption         =   "&About"
      End
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62b oracle (see Module1)

Private Sub Timer1_Timer()
    Tick Me
End Sub

Private Sub Form_Resize()
    Out "  ev Form_Resize " & ScaleHeight
End Sub

Private Sub OLE1_GotFocus()
    Out "  ev GotFocus"
End Sub

Private Sub OLE1_LostFocus()
    Out "  ev LostFocus"
End Sub

Private Sub mnuFile_Click()
    Out "  ev click mnuFile"
End Sub

Private Sub mnuNew_Click()
    Out "  ev click mnuNew"
End Sub

Private Sub mnuExit_Click()
    Out "  ev click mnuExit"
End Sub

Private Sub mnuEdit_Click()
    Out "  ev click mnuEdit"
End Sub

Private Sub mnuCut_Click()
    Out "  ev click mnuCut"
End Sub

Private Sub mnuTools_Click()
    Out "  ev click mnuTools"
    mnuChk.Checked = Not mnuChk.Checked
End Sub

Private Sub mnuOpt_Click()
    Out "  ev click mnuOpt"
End Sub

Private Sub mnuChk_Click()
    Out "  ev click mnuChk"
End Sub

Private Sub mnuHelp_Click()
    Out "  ev click mnuHelp"
End Sub

Private Sub mnuAbout_Click()
    Out "  ev click mnuAbout"
End Sub
