VERSION 5.00
Object = "{F72CC888-5ADC-101B-A56C-00AA003668DC}#1.0#0"; "ANIBTN32.OCX"
Object = "{0842D103-1E19-101B-9AAF-1A1626551E7C}#1.0#0"; "GRAPH32.OCX"
Object = "{B9D22273-0C24-101B-AEBD-04021C009402}#1.0#0"; "KEYSTA32.OCX"
Object = "{27395F88-0C0C-101B-A3C9-08002B2F49FB}#1.1#0"; "PicClp32.Ocx"
Object = "{C1A8AF28-1257-101B-8FB0-0020AF039CA3}#1.1#0"; "mci32.Ocx"
Object = "{20C62CAE-15DA-101B-B9A8-444553540000}#1.1#0"; "msmapi32.Ocx"
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form Form5 
   Appearance      =   0  'Flat
   BackColor       =   &H80000005&
   Caption         =   "More VBX"
   ClientHeight    =   4995
   ClientLeft      =   1005
   ClientTop       =   1500
   ClientWidth     =   6990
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
   LinkTopic       =   "Form5"
   PaletteMode     =   1  'UseZOrder
   ScaleHeight     =   4995
   ScaleWidth      =   6990
   Begin Threed.SSFrame SSFrame1 
      Height          =   1335
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2655
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   14
      Caption         =   "3D frame"
      ForeColor       =   0
      Font3D          =   1
      Begin Threed.SSOption SSOption1 
         Height          =   255
         Left            =   120
         TabIndex        =   1
         Top             =   360
         Width           =   1815
         _Version        =   65536
         _ExtentX        =   2646
         _ExtentY        =   1323
         _StockProps     =   78
         Caption         =   "3D option"
         ForeColor       =   0
         Value           =   -1  'True
      End
   End
   Begin Threed.SSRibbon SSRibbon1 
      Height          =   495
      Left            =   3120
      TabIndex        =   6
      Top             =   240
      Width           =   495
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   65
      BackColor       =   -2147483633
      Value           =   -1  'True
      GroupNumber     =   2
   End
   Begin AniBtn.AniPushButton AniPushButton1 
      Height          =   735
      Left            =   3840
      TabIndex        =   2
      Top             =   240
      Width           =   1095
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   111
      Caption         =   "Ani"
      Picture         =   "FORM5.frx":0000
      Cycle           =   1
   End
   Begin GraphLib.Graph Graph1 
      Height          =   1575
      Left            =   240
      TabIndex        =   3
      Top             =   1800
      Width           =   2655
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   2646
      _StockProps     =   96
      BorderStyle     =   1
      NumPoints       =   7
      RandomData      =   1
      ColorData       =   0
      ExtraData       =   0
      ExtraData[]     =   0
      FontFamily      =   0
      FontSize        =   0
      FontStyle       =   0
      GraphData       =   0
      GraphData[]     =   0
      LabelText       =   0
      LegendText      =   0
      PatternData     =   0
      SymbolData      =   0
      XPosData        =   0
      XPosData[]      =   0
   End
   Begin KeyStatLib.MhState MhState1 
      Height          =   375
      Left            =   3120
      TabIndex        =   4
      Top             =   1800
      Width           =   855
      _Version        =   65536
      _ExtentX        =   2646
      _ExtentY        =   1323
      _StockProps     =   65
      Style           =   1
   End
   Begin PicClip.PictureClip PictureClip1 
      Left            =   15
      Top             =   15
      _ExtentX        =   1720
      _ExtentY        =   661
      _Version        =   393216
      Rows            =   2
      Cols            =   3
   End
   Begin MCI.MMControl MMControl1 
      Height          =   495
      Left            =   240
      TabIndex        =   5
      Top             =   3600
      Width           =   3540
      _ExtentX        =   6244
      _ExtentY        =   873
      _Version        =   393216
      DeviceType      =   "WaveAudio"
      FileName        =   ""
   End
   Begin MSMAPI.MAPISession MapiSession1 
      Left            =   4200
      Top             =   3600
      _ExtentX        =   1005
      _ExtentY        =   1005
      _Version        =   393216
      DownloadMail    =   -1  'True
      LogonUI         =   -1  'True
      NewSession      =   0   'False
      UserName        =   "demo"
   End
   Begin MSMAPI.MAPIMessages MapiMessages1 
      Left            =   4800
      Top             =   3600
      _ExtentX        =   1005
      _ExtentY        =   1005
      _Version        =   393216
      AddressEditFieldCount=   1
      AddressModifiable=   0   'False
      AddressResolveUI=   0   'False
      FetchSorted     =   0   'False
      FetchUnreadOnly =   0   'False
   End
End
Attribute VB_Name = "Form5"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
