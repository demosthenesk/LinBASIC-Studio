VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Object = "{7A080CC8-26E2-101B-AEBD-04021C009402}#1.0#0"; "GAUGE32.OCX"
Object = "{0842D103-1E19-101B-9AAF-1A1626551E7C}#1.0#0"; "GRAPH32.OCX"
Object = "{A8B3B723-0B5A-101B-B22E-00AA0037B2FC}#1.0#0"; "GRID32.OCX"
Object = "{BE4F3AC8-AEC9-101A-947B-00DD010F7B46}#1.0#0"; "MSOUTL32.OCX"
Object = "{B16553C3-06DB-101B-85B2-0000C009BE81}#1.0#0"; "SPIN32.OCX"
Object = "{F72CC888-5ADC-101B-A56C-00AA003668DC}#1.0#0"; "ANIBTN32.OCX"
Object = "{B9D22273-0C24-101B-AEBD-04021C009402}#1.0#0"; "KEYSTA32.OCX"
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   7500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   9990
   LinkTopic       =   "Form1"
   ScaleHeight     =   7500
   ScaleWidth      =   9990
   Begin Threed.SSCheck SSCheck1 
      Height          =   735
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   78
      Caption         =   "Caption_1"
      ForeColor       =   255
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   -1  'True
      Alignment       =   1
      Value           =   -1  'True
      Font3D          =   1
      MousePointer    =   1
   End
   Begin Threed.SSFrame SSFrame1 
      Height          =   735
      Left            =   2020
      TabIndex        =   1
      Top             =   120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   14
      Caption         =   "Caption_1"
      ForeColor       =   255
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Alignment       =   1
      ShadowColor     =   1
      Font3D          =   1
      ShadowStyle     =   1
      MousePointer    =   1
      Enabled         =   -1  'True
   End
   Begin Threed.SSCommand SSCommand1 
      Height          =   735
      Left            =   3920
      TabIndex        =   2
      Top             =   120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   78
      Caption         =   "Caption_1"
      ForeColor       =   255
      Enabled         =   -1  'True
      BevelWidth      =   3
      Value           =   -1  'True
      Font3D          =   1
      RoundedCorners  =   -1  'True
      Outline         =   -1  'True
      AutoSize        =   1
      MousePointer    =   1
   End
   Begin Threed.SSPanel SSPanel1 
      Height          =   735
      Left            =   5820
      TabIndex        =   3
      Top             =   120
      Width           =   1020
      _Version        =   65536
      _ExtentX        =   1799
      _ExtentY        =   1296
      _StockProps     =   15
      Caption         =   "Caption_1"
      ForeColor       =   255
      BackColor       =   255
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BevelWidth      =   3
      BevelOuter      =   1
      BevelInner      =   1
      RoundedCorners  =   -1  'True
      Outline         =   -1  'True
      FloodType       =   1
      FloodColor      =   255
      FloodPercent    =   3
      FloodShowPct    =   -1  'True
      ShadowColor     =   1
      Font3D          =   1
      Alignment       =   1
      Autosize        =   1
      MousePointer    =   1
      Enabled         =   -1  'True
   End
   Begin Threed.SSOption SSOption1 
      Height          =   735
      Left            =   7720
      TabIndex        =   4
      Top             =   120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   78
      Caption         =   "Caption_1"
      ForeColor       =   255
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   -1  'True
      Alignment       =   1
      Font3D          =   1
      MousePointer    =   1
   End
   Begin Threed.SSRibbon SSRibbon1 
      Height          =   735
      Left            =   120
      TabIndex        =   5
      Top             =   1120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   65
      BackColor       =   255
      Enabled         =   -1  'True
      Value           =   -1  'True
      GroupNumber     =   3
      GroupAllowAllUp =   -1  'True
      Autosize        =   1
      RoundedCorners  =   -1  'True
      BevelWidth      =   3
      Outline         =   -1  'True
      MousePointer    =   1
   End
   Begin GaugeLib.Gauge Gauge1 
      Height          =   735
      Left            =   2020
      TabIndex        =   6
      Top             =   1120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   73
      ForeColor       =   255
      BackColor       =   255
      Enabled         =   -1  'True
      InnerTop        =   3
      InnerLeft       =   3
      InnerRight      =   3
      InnerBottom     =   3
      Max             =   3
      Min             =   3
      Value           =   3
      Style           =   1
      Autosize        =   -1  'True
      NeedleWidth     =   3
      MousePointer    =   1
   End
   Begin MSGrid.Grid Grid1 
      Height          =   735
      Left            =   3920
      TabIndex        =   7
      Top             =   1120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   77
      ForeColor       =   255
      BackColor       =   255
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   -1  'True
      Rows            =   3
      Cols            =   3
      FixedRows       =   2
      FixedCols       =   2
      ScrollBars      =   1
      GridLines       =   -1  'True
      GridLineWidth   =   3
      FillStyle       =   1
      HighLight       =   -1  'True
      MousePointer    =   1
   End
   Begin MSOutl.Outline Outline1 
      Height          =   735
      Left            =   5820
      TabIndex        =   8
      Top             =   1120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   77
      ForeColor       =   255
      BackColor       =   255
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   -1  'True
      MousePointer    =   1
      PathSeparator   =   "PathSeparator_1"
      Style           =   1
   End
   Begin Spin.SpinButton SpinButton1 
      Height          =   735
      Left            =   7720
      TabIndex        =   9
      Top             =   1120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   73
      ForeColor       =   255
      BackColor       =   255
      Enabled         =   -1  'True
      BorderColor     =   255
      BorderThickness =   3
      Delay           =   3
      LightColor      =   255
      MousePointer    =   1
      ShadeColor      =   255
      ShadowBackColor =   255
      ShadowForeColor =   255
      ShadowThickness =   3
      SpinOrientation =   1
      TdThickness     =   3
   End
   Begin AniBtn.AniPushButton AniPushButton1 
      Height          =   735
      Left            =   120
      TabIndex        =   10
      Top             =   2120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   1296
      _ExtentY        =   344
      _StockProps     =   111
      Caption         =   "Caption_1"
      ForeColor       =   255
      BackColor       =   255
      BorderStyle     =   1
      Enabled         =   -1  'True
      Picture         =   "Form1b.frx":0000
      Cycle           =   1
      Value           =   3
      TextXpos        =   3
      TextYpos        =   3
      TextPosition    =   1
      PictureXpos     =   3
      PictureYpos     =   3
      PictDrawMode    =   1
      Speed           =   3
      ClickFilter     =   1
      ClearFirst      =   -1  'True
      HideFocusBox    =   -1  'True
      MousePointer    =   1
   End
   Begin KeyStatLib.MhState MhState1 
      Height          =   735
      Left            =   2020
      TabIndex        =   11
      Top             =   2120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   65
      BackColor       =   255
      Enabled         =   -1  'True
      Style           =   1
      Autosize        =   -1  'True
      TimerInterval   =   3
      MousePointer    =   1
   End
   Begin GraphLib.Graph Graph1 
      Height          =   735
      Left            =   3920
      TabIndex        =   12
      Top             =   2120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   96
      BorderStyle     =   1
      Enabled         =   -1  'True
      Background      =   1
      BottomTitle     =   "BottomTitle_1"
      Foreground      =   1
      GraphCaption    =   "GraphCaption_1"
      GraphStyle      =   3
      GraphTitle      =   "GraphTitle_1"
      GraphType       =   1
      GridStyle       =   1
      IndexStyle      =   1
      LabelEvery      =   3
      LeftTitle       =   "LeftTitle_1"
      LegendStyle     =   1
      LineStats       =   1
      NumPoints       =   3
      NumSets         =   3
      Palette         =   1
      PatternedLines  =   1
      PrintStyle      =   1
      RandomData      =   1
      TickEvery       =   3
      YAxisMax        =   3
      YAxisMin        =   3
      YAxisPos        =   1
      YAxisStyle      =   1
      YAxisTicks      =   3
      ColorData       =   0
      ExtraData       =   0
      ExtraData[]     =   0
      FontFamily      =   4
      FontSize        =   4
      FontStyle       =   4
      GraphData       =   0
      GraphData[]     =   0
      LabelText       =   0
      LegendText      =   0
      PatternData     =   0
      SymbolData      =   0
      XPosData        =   0
      XPosData[]      =   0
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
