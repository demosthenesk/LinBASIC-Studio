VERSION 5.00
Begin VB.Form Form2 
   Caption         =   "OleMenu2"
   ClientHeight    =   4800
   ClientLeft      =   60
   ClientTop       =   630
   ClientWidth     =   6600
   LinkTopic       =   "Form2"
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
   Begin VB.Menu mnu2File 
      Caption         =   "&File"
      Begin VB.Menu mnu2New 
         Caption         =   "&New"
      End
   End
   Begin VB.Menu mnu2View 
      Caption         =   "&View"
      Begin VB.Menu mnu2Zoom 
         Caption         =   "&Zoom"
      End
   End
End
Attribute VB_Name = "Form2"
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

Private Sub mnu2File_Click()
    Out "  ev click mnu2File"
End Sub

Private Sub mnu2New_Click()
    Out "  ev click mnu2New"
End Sub

Private Sub mnu2View_Click()
    Out "  ev click mnu2View"
End Sub

Private Sub mnu2Zoom_Click()
    Out "  ev click mnu2Zoom"
End Sub
