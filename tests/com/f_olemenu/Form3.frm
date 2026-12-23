VERSION 5.00
Begin VB.Form Form3 
   Caption         =   "OleMenu3"
   ClientHeight    =   4800
   ClientLeft      =   60
   ClientTop       =   630
   ClientWidth     =   6600
   LinkTopic       =   "Form3"
   NegotiateMenus  =   0   'False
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
   Begin VB.Menu mnu3File 
      Caption         =   "&File"
      NegotiatePosition=   1  'Left
      Begin VB.Menu mnu3New 
         Caption         =   "&New"
      End
   End
   Begin VB.Menu mnu3Tools 
      Caption         =   "&Tools"
      NegotiatePosition=   2  'Middle
      Begin VB.Menu mnu3Opt 
         Caption         =   "&Options"
      End
   End
End
Attribute VB_Name = "Form3"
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

Private Sub mnu3File_Click()
    Out "  ev click mnu3File"
End Sub

Private Sub mnu3New_Click()
    Out "  ev click mnu3New"
End Sub

Private Sub mnu3Tools_Click()
    Out "  ev click mnu3Tools"
End Sub

Private Sub mnu3Opt_Click()
    Out "  ev click mnu3Opt"
End Sub
