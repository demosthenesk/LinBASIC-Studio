VERSION 5.00
Begin VB.Form frmAbout 
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "About MyApp"
   ClientHeight    =   3195
   ClientLeft      =   45
   ClientTop       =   330
   ClientWidth     =   5730
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   3195
   ScaleWidth      =   5730
   ShowInTaskbar   =   0   'False
   StartUpPosition =   1  'CenterOwner
   Begin VB.Label lblTitle 
      Caption         =   "Application Title"
      Height          =   360
      Left            =   240
      TabIndex        =   1
      Top             =   240
      Width           =   5175
      ForeColor       =   &H00000000&
   End
   Begin VB.Label lblVersion 
      Caption         =   "Version"
      Height          =   255
      Left            =   240
      TabIndex        =   2
      Top             =   660
      Width           =   5175
   End
   Begin VB.Label lblDescription 
      Caption         =   "App Description"
      Height          =   735
      Left            =   240
      TabIndex        =   3
      Top             =   1020
      Width           =   5175
   End
   Begin VB.Line linSeparator 
      BorderColor     =   &H00808080&
      X1              =   240
      X2              =   5490
      Y1              =   1920
      Y2              =   1920
   End
   Begin VB.Label lblNote 
      Caption         =   "This program is provided as it is, without any warranty."
      Height          =   735
      Left            =   240
      TabIndex        =   4
      Top             =   2100
      Width           =   3855
   End
   Begin VB.CommandButton cmdOK 
      Caption         =   "OK"
      Cancel          =   -1  'True
      Default         =   -1  'True
      Height          =   375
      Left            =   4260
      TabIndex        =   0
      Top             =   2100
      Width           =   1260
   End
   Begin VB.CommandButton cmdSysInfo 
      Caption         =   "&System Info..."
      Height          =   375
      Left            =   4260
      TabIndex        =   5
      Top             =   2580
      Width           =   1260
   End
End
Attribute VB_Name = "frmAbout"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' An About box: the name, version and description of the program come from App (Project > Properties > Make).

Private Sub Form_Load()
    Me.Caption = "About " & App.Title
    lblTitle.Caption = App.Title
    lblVersion.Caption = "Version " & App.Major & "." & App.Minor & "." & App.Revision
    If Len(App.FileDescription) > 0 Then lblDescription.Caption = App.FileDescription
End Sub

Private Sub cmdOK_Click()
    Unload Me
End Sub

Private Sub cmdSysInfo_Click()
    ' the system information program of Windows, if there is one
    On Error Resume Next
    Shell "msinfo32.exe", vbNormalFocus
    If Err.Number <> 0 Then
        MsgBox "The system information program is not available on this computer.", vbInformation, App.Title
    End If
End Sub
