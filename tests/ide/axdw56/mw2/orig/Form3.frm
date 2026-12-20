VERSION 5.00
Begin VB.Form Form3 
   AutoRedraw      =   -1  'True
   BackColor       =   &H00C0FFC0&
   Caption         =   "Kitchen"
   ClientHeight    =   2400
   ClientLeft      =   120
   ClientTop       =   450
   ClientWidth     =   3600
   ControlBox      =   0   'False
   BeginProperty Font 
      Name            =   "Arial"
      Size            =   9.75
      Charset         =   0
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   ForeColor       =   &H00800000&
   KeyPreview      =   -1  'True
   LinkTopic       =   "Form3"
   MDIChild        =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   2400
   ScaleMode       =   1  'Twip
   ScaleWidth      =   3600
   ShowInTaskbar   =   0   'False
   WindowState     =   0  'Normal
   Begin VB.Timer Timer1 
      Interval        =   1000
      Left            =   2880
      Top             =   120
   End
   Begin VB.Menu mnuA 
      Caption         =   "&A"
      NegotiatePosition=   1  'Left
      Begin VB.Menu mnuB 
         Caption         =   "&B"
      End
   End
   Begin VB.Menu mnuC 
      Caption         =   "&C"
      Visible         =   0   'False
      Begin VB.Menu mnuD 
         Caption         =   "&D"
      End
   End
End
Attribute VB_Name = "Form3"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim x As Single

Private Sub Form_Activate()
    Me.Width = 100
    x = Me.Width
    Me.Height = 5: Me.Top = 1
    Me.Move 0, 0
End Sub

Private Sub Form_Click()
    Me.WindowState = 2
    Me.Icon = LoadPicture("")
    Me.PopupMenu mnuC
    PopupMenu mnuC
    Caption = "x"
    Me.Refresh
    Me.Cls
    Show
    Hide
    Load Form3
    Unload Form3
    Me.SetFocus
End Sub

Private Sub Form_Deactivate()
    x = 2 ' End here
End Sub

Private Sub Form_Initialize()
    x = 3
End Sub

Private Sub Form_KeyPress(KeyAscii As Integer)
    If KeyAscii = 27 Then Unload Me
End Sub

Private Sub Form_Paint()
    Me.Print "paint"; Me.ScaleHeight
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Cancel = False
End Sub

Private Sub Form_Terminate()
    x = 0
End Sub

Private Sub Timer1_Timer()
    Me.BackColor = vbRed
    Debug.Print Me.Name, Form3.Caption
End Sub
