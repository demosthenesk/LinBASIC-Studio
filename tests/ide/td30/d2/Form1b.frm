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
      Caption         =   "Caption_2"
      ForeColor       =   65280
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   0   'False
      Alignment       =   1
      Font3D          =   4
      MousePointer    =   99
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
      Caption         =   "Caption_2"
      ForeColor       =   65280
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Alignment       =   2
      ShadowColor     =   1
      Font3D          =   4
      ShadowStyle     =   1
      MousePointer    =   99
      Enabled         =   0   'False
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
      Caption         =   "Caption_2"
      ForeColor       =   65280
      Enabled         =   0   'False
      BevelWidth      =   7
      Font3D          =   4
      RoundedCorners  =   0   'False
      Outline         =   0   'False
      AutoSize        =   2
      MousePointer    =   99
   End
   Begin Threed.SSPanel SSPanel1 
      Height          =   735
      Left            =   5820
      TabIndex        =   3
      Top             =   120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   15
      Caption         =   "Caption_2"
      ForeColor       =   65280
      BackColor       =   65280
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BevelWidth      =   7
      BorderWidth     =   7
      BevelInner      =   2
      RoundedCorners  =   0   'False
      FloodType       =   5
      FloodColor      =   65280
      FloodPercent    =   7
      FloodShowPct    =   0   'False
      ShadowColor     =   1
      Font3D          =   4
      Alignment       =   8
      Autosize        =   3
      MousePointer    =   99
      Enabled         =   0   'False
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
      Caption         =   "Caption_2"
      ForeColor       =   65280
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   0   'False
      Alignment       =   1
      Font3D          =   4
      MousePointer    =   99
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
      BackColor       =   65280
      Enabled         =   0   'False
      GroupNumber     =   7
      GroupAllowAllUp =   0   'False
      PictureDnChange =   2
      Autosize        =   2
      RoundedCorners  =   0   'False
      BevelWidth      =   7
      Outline         =   0   'False
      MousePointer    =   99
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
      ForeColor       =   65280
      BackColor       =   65280
      Enabled         =   0   'False
      InnerTop        =   7
      InnerLeft       =   7
      InnerRight      =   7
      InnerBottom     =   7
      Max             =   7
      Min             =   7
      Value           =   7
      Style           =   3
      NeedleWidth     =   7
      MousePointer    =   99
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
      ForeColor       =   65280
      BackColor       =   65280
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   0   'False
      Rows            =   7
      Cols            =   7
      FixedRows       =   6
      FixedCols       =   6
      GridLines       =   0   'False
      GridLineWidth   =   7
      FillStyle       =   1
      HighLight       =   0   'False
      MousePointer    =   99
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
      ForeColor       =   65280
      BackColor       =   65280
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Enabled         =   0   'False
      MousePointer    =   99
      PathSeparator   =   "PathSeparator_2"
      Style           =   5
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
      ForeColor       =   65280
      BackColor       =   65280
      Enabled         =   0   'False
      BorderColor     =   65280
      BorderThickness =   7
      Delay           =   7
      LightColor      =   65280
      MousePointer    =   99
      ShadeColor      =   65280
      ShadowBackColor =   65280
      ShadowForeColor =   65280
      ShadowThickness =   7
      SpinOrientation =   1
      TdThickness     =   7
   End
   Begin AniBtn.AniPushButton AniPushButton1 
      Height          =   735
      Left            =   120
      TabIndex        =   10
      Top             =   2120
      Width           =   1575
      _Version        =   65536
      _ExtentX        =   2778
      _ExtentY        =   1296
      _StockProps     =   111
      Caption         =   "Caption_2"
      ForeColor       =   65280
      BackColor       =   65280
      BorderStyle     =   1
      Enabled         =   0   'False
      Picture         =   "Form1b.frx":0000
      Cycle           =   2
      Value           =   7
      TextXpos        =   7
      TextYpos        =   7
      TextPosition    =   4
      PictureXpos     =   7
      PictureYpos     =   7
      PictDrawMode    =   2
      Speed           =   7
      ClickFilter     =   3
      MousePointer    =   99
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
      BackColor       =   65280
      Enabled         =   0   'False
      Style           =   3
      TimerInterval   =   7
      MousePointer    =   99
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
      Enabled         =   0   'False
      BottomTitle     =   "BottomTitle_2"
      GraphCaption    =   "GraphCaption_2"
      GraphStyle      =   7
      GraphTitle      =   "GraphTitle_2"
      GraphType       =   11
      GridStyle       =   3
      IndexStyle      =   1
      LabelEvery      =   7
      Labels          =   3
      LeftTitle       =   "LeftTitle_2"
      LegendStyle     =   1
      LineStats       =   15
      NumPoints       =   7
      NumSets         =   7
      Palette         =   2
      PatternedLines  =   1
      PrintStyle      =   3
      RandomData      =   1
      TickEvery       =   7
      Ticks           =   3
      YAxisMax        =   7
      YAxisMin        =   7
      YAxisPos        =   2
      YAxisStyle      =   2
      YAxisTicks      =   7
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
