VERSION 5.00
Begin VB.Form frmSplash 
   BorderStyle     =   3  'Fixed Dialog
   ClientHeight    =   3840
   ClientLeft      =   210
   ClientTop       =   1365
   ClientWidth     =   6990
   ControlBox      =   0   'False
   KeyPreview      =   -1  'True
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   3840
   ScaleWidth      =   6990
   ShowInTaskbar   =   0   'False
   StartUpPosition =   2  'CenterScreen
   Begin VB.Frame fraSplash 
      Height          =   3570
      Left            =   150
      TabIndex        =   0
      Top             =   60
      Width           =   6690
      Begin VB.Label lblCompany 
         Alignment       =   0  'Left Justify
         Caption         =   "Company"
         Height          =   255
         Left            =   300
         TabIndex        =   1
         Top             =   300
         Width           =   6000
      End
      Begin VB.Label lblProductName 
         Alignment       =   0  'Left Justify
         Caption         =   "Product"
         Height          =   480
         Left            =   300
         TabIndex        =   2
         Top             =   900
         Width           =   6000
      End
      Begin VB.Label lblPlatform 
         Alignment       =   1  'Right Justify
         Caption         =   "Platform"
         Height          =   255
         Left            =   300
         TabIndex        =   3
         Top             =   1500
         Width           =   6000
      End
      Begin VB.Label lblVersion 
         Alignment       =   1  'Right Justify
         Caption         =   "Version"
         Height          =   255
         Left            =   300
         TabIndex        =   4
         Top             =   1860
         Width           =   6000
      End
      Begin VB.Label lblCopyright 
         Alignment       =   0  'Left Justify
         Caption         =   "Copyright"
         Height          =   255
         Left            =   300
         TabIndex        =   5
         Top             =   2700
         Width           =   6000
      End
      Begin VB.Label lblLicenseTo 
         Alignment       =   0  'Left Justify
         Caption         =   "Licensed to"
         Height          =   255
         Left            =   300
         TabIndex        =   6
         Top             =   3060
         Width           =   6000
      End
   End
End
Attribute VB_Name = "frmSplash"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' A splash screen: the names come from App. Any key or a click closes it.

Private Sub Form_Load()
    lblCompany.Caption = App.CompanyName
    lblProductName.Caption = App.Title
    lblVersion.Caption = "Version " & App.Major & "." & App.Minor & "." & App.Revision
    lblCopyright.Caption = App.LegalCopyright
    lblLicenseTo.Caption = "Licensed to " & Environ$("USERNAME") & Environ$("USER")
    #If Win32 Then
        lblPlatform.Caption = "Windows"
    #Else
        lblPlatform.Caption = "Linux"
    #End If
End Sub

Private Sub Form_KeyPress(KeyAscii As Integer)
    Unload Me
End Sub

Private Sub fraSplash_Click()
    Unload Me
End Sub
