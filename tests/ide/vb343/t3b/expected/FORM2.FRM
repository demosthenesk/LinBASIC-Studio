VERSION 5.00
Object = "{A8B3B723-0B5A-101B-B22E-00AA0037B2FC}#1.0#0"; "GRID32.OCX"
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "comdlg32.ocx"
Begin VB.Form Form2 
   Appearance      =   0  'Flat
   BackColor       =   &H80000005&
   Caption         =   "VBX Form"
   ClientHeight    =   4740
   ClientLeft      =   1260
   ClientTop       =   1545
   ClientWidth     =   6915
   BeginProperty Font 
      Name            =   "MS Sans Serif"
      Size            =   8.25
      Charset         =   161
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   ForeColor       =   &H80000008&
   LinkTopic       =   "Form2"
   PaletteMode     =   1  'UseZOrder
   ScaleHeight     =   4740
   ScaleWidth      =   6915
   Begin VB.PictureBox SSPanel1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H00000000&
      Height          =   615
      Left            =   240
      ScaleHeight     =   585
      ScaleWidth      =   2625
      TabIndex        =   0
      Top             =   240
      Width           =   2655
      Begin VB.PictureBox SSCheck1 
         Appearance      =   0  'Flat
         BackColor       =   &H80000005&
         ForeColor       =   &H00000000&
         Height          =   255
         Left            =   120
         ScaleHeight     =   225
         ScaleWidth      =   1305
         TabIndex        =   1
         Top             =   180
         Width           =   1335
      End
   End
   Begin VB.PictureBox SSCommand1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   495
      Left            =   3120
      ScaleHeight     =   465
      ScaleWidth      =   1425
      TabIndex        =   2
      Top             =   240
      Width           =   1455
   End
   Begin MSGrid.Grid Grid1 
      Height          =   1215
      Left            =   240
      TabIndex        =   3
      Top             =   1080
      Width           =   3015
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   77
      Rows            =   5
      Cols            =   4
   End
   Begin VB.PictureBox Spin1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   495
      Left            =   3480
      ScaleHeight     =   465
      ScaleWidth      =   225
      TabIndex        =   8
      Top             =   1080
      Width           =   255
   End
   Begin VB.PictureBox Gauge1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H00FF0000&
      Height          =   375
      Left            =   3960
      ScaleHeight     =   345
      ScaleWidth      =   2505
      TabIndex        =   9
      Top             =   1080
      Width           =   2535
   End
   Begin VB.PictureBox MaskEdBox1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   240
      ScaleHeight     =   345
      ScaleWidth      =   1665
      TabIndex        =   4
      Top             =   2520
      Width           =   1695
   End
   Begin VB.PictureBox MSComm1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   480
      Left            =   2400
      ScaleHeight     =   450
      ScaleWidth      =   1170
      TabIndex        =   10
      Top             =   2520
      Width           =   1200
   End
   Begin MSComDlg.CommonDialog CMDialog1 
      Left            =   3000
      Top             =   2520
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   393216
      DialogTitle     =   "Pick one"
      Filter          =   "Text (*.txt)|*.txt"
      FontSize        =   0
      MaxFileSize     =   256
   End
   Begin VB.PictureBox Outline1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   1215
      Left            =   3720
      ScaleHeight     =   1185
      ScaleWidth      =   2745
      TabIndex        =   5
      Top             =   2520
      Width           =   2775
   End
   Begin VB.PictureBox FooBox1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   735
      Left            =   2160
      ScaleHeight     =   705
      ScaleWidth      =   1305
      TabIndex        =   7
      Top             =   3840
      Width           =   1335
   End
   Begin VB.OLE OLE1 
      Appearance      =   0  'Flat
      Height          =   735
      Left            =   240
      TabIndex        =   6
      Top             =   3240
      Width           =   1695
   End
End
Attribute VB_Name = "Form2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Private Sub SSCommand1_Click()
    SSPanel1.Caption = "clicked"
End Sub
