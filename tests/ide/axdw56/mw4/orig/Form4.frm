VERSION 5.00
Begin VB.Form Form4 
   Caption         =   "Both events"
   ClientHeight    =   3195
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4680
   LinkTopic       =   "Form4"
   ScaleHeight     =   3195
   ScaleWidth      =   4680
   StartUpPosition =   3  'Windows Default
   Begin VB.CommandButton Command1 
      Caption         =   "Go"
      Height          =   375
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   1215
   End
   Begin VB.Menu mnuEdit 
      Caption         =   "&Edit"
      NegotiatePosition=   1  'Left
      Begin VB.Menu mnuCopy 
         Caption         =   "&Copy"
      End
   End
End
Attribute VB_Name = "Form4"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Started As Boolean

Private Sub Form_Initialize()
    Started = False
End Sub

Private Sub Form_Load()
    Started = True
    Me.Caption = "Loaded"
    Form4.Top = 0
End Sub

Private Sub Command1_Click()
    Dim s As String
    s = Me.Caption & " " & Me.Width
    s = Me.ScaleWidth & s
    Show
    Form5.Show
    Unload Me
End Sub

Private Sub Form_Terminate()
    Started = False
End Sub
