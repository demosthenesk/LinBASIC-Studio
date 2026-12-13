VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Spy test"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   2400
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   200
      Left            =   4200
      Top             =   1800
   End
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   240
      TabIndex        =   1
      Text            =   "abc"
      Top             =   960
      Width           =   2175
   End
   Begin VB.CommandButton Command1 
      Caption         =   "Press"
      Height          =   495
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   1575
   End
   Begin VB.Frame Frame1 
      Caption         =   "Box"
      Height          =   855
      Left            =   2640
      TabIndex        =   2
      Top             =   240
      Width           =   1815
      Begin VB.CheckBox Check1 
         Caption         =   "On"
         Height          =   255
         Left            =   120
         TabIndex        =   3
         Top             =   360
         Width           =   1335
      End
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 45: the program the Spy test (tests/ide t_spy45) looks at: after the IDE side is ready (go.txt), a click,
' a change of the text, a resize of the form, then the end
Private n As Long

Private Sub Command1_Click()
    Text1.Text = "clicked"
End Sub

Private Sub Timer1_Timer()
    If Dir$(App.Path & "/go.txt") = "" Then Exit Sub
    n = n + 1
    If n = 2 Then Command1.Value = True
    If n = 3 Then Me.Width = Me.Width + 600
    If n = 6 Then Unload Me
End Sub
