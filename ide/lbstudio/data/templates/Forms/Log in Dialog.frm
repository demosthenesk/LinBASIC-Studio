VERSION 5.00
Begin VB.Form frmLogin 
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "Login"
   ClientHeight    =   1545
   ClientLeft      =   45
   ClientTop       =   330
   ClientWidth     =   3750
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   1545
   ScaleWidth      =   3750
   ShowInTaskbar   =   0   'False
   StartUpPosition =   2  'CenterScreen
   Begin VB.Label lblLabels 
      Caption         =   "&User Name:"
      Height          =   270
      Index           =   0
      Left            =   105
      TabIndex        =   0
      Top             =   150
      Width           =   1080
   End
   Begin VB.TextBox txtUserName 
      Height          =   315
      Left            =   1290
      TabIndex        =   1
      Top             =   135
      Width           =   2325
   End
   Begin VB.Label lblLabels 
      Caption         =   "&Password:"
      Height          =   270
      Index           =   1
      Left            =   105
      TabIndex        =   2
      Top             =   540
      Width           =   1080
   End
   Begin VB.TextBox txtPassword 
      Height          =   315
      Left            =   1290
      TabIndex        =   3
      Top             =   525
      Width           =   2325
      IMEMode         =   3  'DISABLE
      PasswordChar    =   "*"
   End
   Begin VB.CommandButton cmdOK 
      Caption         =   "OK"
      Default         =   -1  'True
      Height          =   375
      Left            =   495
      TabIndex        =   4
      Top             =   1020
      Width           =   1140
   End
   Begin VB.CommandButton cmdCancel 
      Caption         =   "Cancel"
      Cancel          =   -1  'True
      Height          =   375
      Left            =   2100
      TabIndex        =   5
      Top             =   1020
      Width           =   1140
   End
End
Attribute VB_Name = "frmLogin"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' A login box. After Show vbModal, LoginSucceeded says whether the password was right.

Public LoginSucceeded As Boolean

Private Sub Form_Load()
    txtUserName.Text = Environ$("USERNAME")
    If Len(txtUserName.Text) = 0 Then txtUserName.Text = Environ$("USER")
End Sub

Private Sub cmdCancel_Click()
    LoginSucceeded = False
    Me.Hide
End Sub

Private Sub cmdOK_Click()
    ' check the password here (this one takes "password")
    If txtPassword.Text = "password" Then
        LoginSucceeded = True
        Me.Hide
    Else
        MsgBox "The password is not correct. Try again.", vbExclamation, "Login"
        txtPassword.SetFocus
        txtPassword.SelStart = 0
        txtPassword.SelLength = Len(txtPassword.Text)
    End If
End Sub
