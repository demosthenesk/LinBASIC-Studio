VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "f_ucresize"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   6000
   Begin UCResize.Amb Amb1 
      Height          =   600
      Left            =   120
      TabIndex        =   3
      Top             =   2400
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
      V               =   4
   End
   Begin UCResize.EarlyH EarlyH1 
      Height          =   600
      Left            =   120
      TabIndex        =   2
      Top             =   1680
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
      V               =   3
   End
   Begin UCResize.Early Early1 
      Height          =   600
      Left            =   120
      TabIndex        =   1
      Top             =   960
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
      V               =   2
   End
   Begin UCResize.Plain Plain1 
      Height          =   600
      Left            =   120
      TabIndex        =   0
      Top             =   240
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
      V               =   5
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    L "form load"
End Sub
Private Sub Form_Activate()
    L "form activate"
    Unload Me
End Sub
