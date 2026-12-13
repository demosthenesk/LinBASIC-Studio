VERSION 2.00
Begin Form Form5 
   Caption         =   "More VBX"
   ClientHeight    =   5000
   ClientLeft      =   1000
   ClientTop       =   1500
   ClientWidth     =   7000
   Height          =   5400
   Left            =   940
   LinkTopic       =   "Form5"
   ScaleHeight     =   5000
   ScaleWidth      =   7000
   Top             =   1155
   Width           =   7120
   Begin SSFrame SSFrame1 
      Caption         =   "3D frame"
      Font3D          =   1  'Raised w/light shading
      ForeColor       =   &H00000000&
      Height          =   1335
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2655
      Begin SSOption SSOption1 
         Caption         =   "3D option"
         Font3D          =   0  'None
         ForeColor       =   &H00000000&
         Height          =   255
         Left            =   120
         TabIndex        =   1
         Top             =   360
         Value           =   -1  'True
         Width           =   1815
      End
   End
   Begin SSRibbon SSRibbon1 
      GroupNumber     =   2
      Height          =   495
      Left            =   3120
      Top             =   240
      Value           =   -1  'True
      Width           =   495
   End
   Begin AniPushButton AniPushButton1 
      Caption         =   "Ani"
      Cycle           =   1  'Animated
      Height          =   735
      Left            =   3840
      TabIndex        =   2
      Top             =   240
      Width           =   1095
   End
   Begin Graph Graph1 
      GraphType       =   3  '3D Bar
      Height          =   1575
      Left            =   240
      NumPoints       =   7
      TabIndex        =   3
      Top             =   1800
      Width           =   2655
   End
   Begin MhState MhState1 
      Height          =   375
      Left            =   3120
      Style           =   1  'Num Lock
      TabIndex        =   4
      Top             =   1800
      Width           =   855
   End
   Begin PictureClip PictureClip1 
      Cols            =   3
      Left            =   4200
      Rows            =   2
      Top             =   1800
   End
   Begin MMControl MMControl1 
      DeviceType      =   "WaveAudio"
      Height          =   495
      Left            =   240
      TabIndex        =   5
      Top             =   3600
      Width           =   3540
   End
   Begin MapiSession MapiSession1 
      Left            =   4200
      Top             =   3600
      UserName        =   "demo"
   End
   Begin MapiMessages MapiMessages1 
      Left            =   4800
      Top             =   3600
   End
End
