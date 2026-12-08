VERSION 5.00
Begin VB.Form frmOptions 
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "Options"
   ClientHeight    =   3300
   ClientLeft      =   45
   ClientTop       =   330
   ClientWidth     =   5790
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   3300
   ScaleWidth      =   5790
   ShowInTaskbar   =   0   'False
   StartUpPosition =   1  'CenterOwner
   Begin VB.Frame fraSample 
      Caption         =   "Sample Options"
      Height          =   2535
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   5535
      Begin VB.CheckBox chkOption 
         Caption         =   "Show the &toolbar"
         Height          =   255
         Index           =   0
         Left            =   240
         TabIndex        =   1
         Top             =   360
         Width           =   3015
      End
      Begin VB.CheckBox chkOption 
         Caption         =   "Show the status &bar"
         Height          =   255
         Index           =   1
         Left            =   240
         TabIndex        =   2
         Top             =   720
         Width           =   3015
      End
      Begin VB.CheckBox chkOption 
         Caption         =   "&Confirm before closing"
         Height          =   255
         Index           =   2
         Left            =   240
         TabIndex        =   3
         Top             =   1080
         Width           =   3015
      End
      Begin VB.OptionButton optSize 
         Caption         =   "&Small"
         Height          =   255
         Index           =   0
         Left            =   3480
         TabIndex        =   4
         Top             =   360
         Width           =   1815
      End
      Begin VB.OptionButton optSize 
         Caption         =   "&Medium"
         Height          =   255
         Index           =   1
         Left            =   3480
         TabIndex        =   5
         Top             =   720
         Width           =   1815
      End
      Begin VB.OptionButton optSize 
         Caption         =   "&Large"
         Height          =   255
         Index           =   2
         Left            =   3480
         TabIndex        =   6
         Top             =   1080
         Width           =   1815
      End
   End
   Begin VB.CommandButton cmdOK 
      Caption         =   "OK"
      Default         =   -1  'True
      Height          =   375
      Left            =   2040
      TabIndex        =   7
      Top             =   2820
      Width           =   1095
   End
   Begin VB.CommandButton cmdCancel 
      Caption         =   "Cancel"
      Cancel          =   -1  'True
      Height          =   375
      Left            =   3270
      TabIndex        =   8
      Top             =   2820
      Width           =   1095
   End
   Begin VB.CommandButton cmdApply 
      Caption         =   "&Apply"
      Height          =   375
      Left            =   4500
      TabIndex        =   9
      Top             =   2820
      Width           =   1095
   End
End
Attribute VB_Name = "frmOptions"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' Options kept in the registry of the program (SaveSetting / GetSetting): Apply keeps them, OK keeps them and closes.

Private Sub Form_Load()
    Dim i As Integer
    For i = 0 To 2
        chkOption(i).Value = Val(GetSetting(App.Title, "Options", "Option" & i, "0"))
    Next
    optSize(Val(GetSetting(App.Title, "Options", "Size", "1"))).Value = True
    cmdApply.Enabled = False
End Sub

Private Sub chkOption_Click(Index As Integer)
    cmdApply.Enabled = True
End Sub

Private Sub optSize_Click(Index As Integer)
    cmdApply.Enabled = True
End Sub

Private Sub cmdApply_Click()
    Dim i As Integer
    For i = 0 To 2
        SaveSetting App.Title, "Options", "Option" & i, CStr(chkOption(i).Value)
        If optSize(i).Value Then SaveSetting App.Title, "Options", "Size", CStr(i)
    Next
    cmdApply.Enabled = False
End Sub

Private Sub cmdOK_Click()
    If cmdApply.Enabled Then cmdApply_Click
    Unload Me
End Sub

Private Sub cmdCancel_Click()
    Unload Me
End Sub
