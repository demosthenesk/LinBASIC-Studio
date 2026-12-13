VERSION 5.00
Object = "{A8B3B723-0B5A-101B-B22E-00AA0037B2FC}#1.0#0"; "GRID32.OCX"
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "ComDlg32.OCX"
Object = "{7A080CC8-26E2-101B-AEBD-04021C009402}#1.0#0"; "GAUGE32.OCX"
Object = "{648A5603-2C6E-101B-82B6-000000000014}#1.1#0"; "MSComm32.Ocx"
Object = "{C932BA88-4374-101B-A56C-00AA003668DC}#1.1#0"; "msmask32.ocx"
Object = "{BE4F3AC8-AEC9-101A-947B-00DD010F7B46}#1.0#0"; "MSOUTL32.OCX"
Object = "{B16553C3-06DB-101B-85B2-0000C009BE81}#1.0#0"; "SPIN32.OCX"
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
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
   Begin Threed.SSPanel SSPanel1 
      Height          =   615
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2655
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   15
      Caption         =   "3D Panel"
      ForeColor       =   0
      BackColor       =   -2147483633
      Font3D          =   2
      Begin Threed.SSCheck SSCheck1 
         Height          =   255
         Left            =   120
         TabIndex        =   1
         Top             =   180
         Width           =   1335
         _Version        =   65536
         _ExtentX        =   2646
         _ExtentY        =   1323
         _StockProps     =   78
         Caption         =   "3D check"
         ForeColor       =   0
         Value           =   -1  'True
      End
   End
   Begin Threed.SSCommand SSCommand1 
      Height          =   495
      Left            =   3120
      TabIndex        =   2
      Top             =   240
      Width           =   1455
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   78
      Caption         =   "3D button"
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
   Begin Spin.SpinButton Spin1 
      Height          =   495
      Left            =   3480
      TabIndex        =   8
      Top             =   1080
      Width           =   255
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   73
   End
   Begin GaugeLib.Gauge Gauge1 
      Height          =   375
      Left            =   3960
      TabIndex        =   9
      Top             =   1080
      Width           =   2535
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   73
      ForeColor       =   16711680
      InnerTop        =   2
      InnerLeft       =   2
      InnerRight      =   2
      InnerBottom     =   2
      Max             =   200
      Value           =   50
   End
   Begin MSMask.MaskEdBox MaskEdBox1 
      Height          =   375
      Left            =   240
      TabIndex        =   4
      Top             =   2520
      Width           =   1695
      _ExtentX        =   2646
      _ExtentY        =   1323
      _Version        =   393216
      Mask            =   "###-####"
      PromptChar      =   "_"
   End
   Begin MSCommLib.MSComm MSComm1 
      Left            =   2400
      Top             =   2520
      _ExtentX        =   1005
      _ExtentY        =   1005
      _Version        =   393216
      DTREnable       =   -1  'True
      ParityReplace   =   32
      BaudRate        =   2400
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
   Begin MSOutl.Outline Outline1 
      Height          =   1215
      Left            =   3720
      TabIndex        =   5
      Top             =   2520
      Width           =   2775
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   77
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
