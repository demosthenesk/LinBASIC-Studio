VERSION 5.00
Object = "{CFC13920-9EF4-11D0-B72F-0000C04D4C0A}#6.0#0"; "MSWLESS.OCX"
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   7995
   LinkTopic       =   "Form1"
   ScaleHeight     =   6000
   ScaleWidth      =   7995
   StartUpPosition =   3  'Windows Default
   Begin MSWLess.WLVScroll WLVScroll1 
      Height          =   1500
      Left            =   7000
      TabIndex        =   8
      Top             =   100
      Width           =   255
      _ExtentX        =   450
      _ExtentY        =   2646
      _Version        =   393216
      LargeChange     =   5
      SmallChange     =   2
      Min             =   5
      Max             =   50
      Value           =   10
      RightToLeft     =   -1  'True
      MousePointer    =   2
      Enabled         =   0   'False
   End
   Begin MSWLess.WLHScroll WLHScroll1 
      Height          =   255
      Left            =   100
      TabIndex        =   7
      Top             =   5500
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   450
      _Version        =   393216
      LargeChange     =   30
      SmallChange     =   3
      Min             =   -10
      Max             =   100
      Value           =   20
      RightToLeft     =   -1  'True
      MousePointer    =   2
      Enabled         =   0   'False
   End
   Begin MSWLess.WLList WLList1 
      Height          =   1200
      Left            =   3400
      TabIndex        =   6
      Top             =   3000
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   2117
      _Version        =   393216
      Sorted          =   -1  'True
      IntegralHeight  =   0   'False
      RightToLeft     =   -1  'True
      MultiSelect     =   1
      Style           =   1
      Columns         =   2
      ForeColor       =   255
      BackColor       =   65535
      Appearance      =   0
      MousePointer    =   3
      Enabled         =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   12
         Charset         =   161
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      OLEDragMode     =   1
      OLEDropMode     =   1
      List            =   "Form1c.frx":0000
   End
   Begin MSWLess.WLCombo WLCombo1 
      Height          =   315
      Left            =   100
      TabIndex        =   5
      Top             =   4500
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   635
      _Version        =   393216
      Style           =   2
      ListCount       =   25612
      IntegralHeight  =   0   'False
      Locked          =   -1  'True
      RightToLeft     =   -1  'True
      Sorted          =   -1  'True
      Text            =   "Combo text"
      ForeColor       =   255
      BackColor       =   65535
      Appearance      =   0
      MousePointer    =   2
      Enabled         =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   161
         Weight          =   700
         Underline       =   -1  'True
         Italic          =   0   'False
         Strikethrough   =   -1  'True
      EndProperty
      OLEDragMode     =   1
      OLEDropMode     =   1
      List            =   "Form1c.frx":001C
   End
   Begin MSWLess.WLOption WLOption1 
      Height          =   375
      Left            =   100
      TabIndex        =   4
      Top             =   3500
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   661
      _Version        =   393216
      Style           =   1
      Alignment       =   1
      MaskColor       =   16711680
      Value           =   -1  'True
      RightToLeft     =   -1  'True
      UseMaskColor    =   -1  'True
      Group           =   "G1"
      Caption         =   "Opt 1"
      ForeColor       =   255
      BackColor       =   65535
      Appearance      =   0
      MousePointer    =   2
      Enabled         =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   161
         Weight          =   700
         Underline       =   -1  'True
         Italic          =   0   'False
         Strikethrough   =   -1  'True
      EndProperty
      OLEDropMode     =   1
   End
   Begin MSWLess.WLCheck WLCheck1 
      Height          =   375
      Left            =   100
      TabIndex        =   3
      Top             =   3000
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   661
      _Version        =   393216
      Caption         =   "Check 1"
      ForeColor       =   255
      BackColor       =   65535
      Appearance      =   0
      MousePointer    =   2
      Enabled         =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   161
         Weight          =   700
         Underline       =   -1  'True
         Italic          =   0   'False
         Strikethrough   =   -1  'True
      EndProperty
      OLEDropMode     =   1
      Alignment       =   1
      Value           =   2
      Style           =   1
      RightToLeft     =   -1  'True
   End
   Begin MSWLess.WLCommand WLCommand1 
      Height          =   500
      Left            =   100
      TabIndex        =   2
      Top             =   2300
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   900
      _Version        =   393216
      Caption         =   "Cmd &1"
      BackColor       =   65535
      Appearance      =   0
      MousePointer    =   11
      Enabled         =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   161
         Weight          =   700
         Underline       =   -1  'True
         Italic          =   0   'False
         Strikethrough   =   -1  'True
      EndProperty
      OLEDropMode     =   1
      Style           =   1
      MaskColor       =   255
      RightToLeft     =   -1  'True
      UseMaskColor    =   -1  'True
   End
   Begin MSWLess.WLFrame WLFrame1 
      Height          =   1500
      Left            =   3400
      TabIndex        =   1
      Top             =   200
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   2646
      _Version        =   393216
      RightToLeft     =   -1  'True
      Caption         =   "Frame 1"
      ForeColor       =   255
      BackColor       =   65535
      Appearance      =   0
      MousePointer    =   2
      Enabled         =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   161
         Weight          =   700
         Underline       =   -1  'True
         Italic          =   0   'False
         Strikethrough   =   -1  'True
      EndProperty
      OLEDropMode     =   1
   End
   Begin MSWLess.WLText WLText1 
      Height          =   1500
      Left            =   100
      TabIndex        =   0
      Top             =   200
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   2646
      _Version        =   393216
      MaxLength       =   50
      Alignment       =   2
      ScrollBars      =   3
      HideSelection   =   0   'False
      Locked          =   -1  'True
      MultiLine       =   -1  'True
      RightToLeft     =   -1  'True
      PasswordChar    =   "*"
      Text            =   "Text 1"
      ForeColor       =   255
      BackColor       =   65535
      Appearance      =   0
      MousePointer    =   3
      Enabled         =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   161
         Weight          =   700
         Underline       =   -1  'True
         Italic          =   0   'False
         Strikethrough   =   -1  'True
      EndProperty
      OLEDragMode     =   1
      OLEDropMode     =   1
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
