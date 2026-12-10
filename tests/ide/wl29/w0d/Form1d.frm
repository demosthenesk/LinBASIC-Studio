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
   Begin MSWLess.WLHScroll WLHScroll1 
      Height          =   255
      Left            =   100
      TabIndex        =   7
      Top             =   5500
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   450
      _Version        =   393216
      Value           =   20
      RightToLeft     =   -1  'True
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
      IntegralHeight  =   0   'False
      RightToLeft     =   -1  'True
      Appearance      =   1
      List            =   "Form1d.frx":0000
   End
   Begin MSWLess.WLCombo WLCombo1 
      Height          =   315
      Left            =   100
      TabIndex        =   5
      Top             =   4500
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   556
      _Version        =   393216
      ListCount       =   25532
      IntegralHeight  =   0   'False
      RightToLeft     =   -1  'True
      Text            =   "Combo text"
      Appearance      =   1
      List            =   "Form1d.frx":001C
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
      RightToLeft     =   -1  'True
      Caption         =   "Opt 1"
      Appearance      =   1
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
      Appearance      =   1
      Style           =   1
      RightToLeft     =   -1  'True
      UseMaskColor    =   -1  'True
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
      Appearance      =   1
      Style           =   1
      RightToLeft     =   -1  'True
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
      BorderStyle     =   1
      Appearance      =   1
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
      Text            =   "Text 1"
      BorderStyle     =   1
      Appearance      =   1
      MousePointer    =   99
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
