VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "f_ucbag"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   Begin UCBag.Bag Bag4 
      Height          =   600
      Left            =   120
      TabIndex        =   3
      Top             =   2640
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
      Text            =   "x"
      Big             =   1.5
   End
   Begin UCBag.Bag Bag3 
      Height          =   600
      Left            =   120
      TabIndex        =   2
      Top             =   1800
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
   End
   Begin UCBag.Bag Bag2 
      Height          =   600
      Left            =   120
      TabIndex        =   1
      Top             =   960
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
      Color           =   5
      Text            =   "x"
      Big             =   2.25
   End
   Begin UCBag.Bag Bag1 
      Height          =   600
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1058
      Color           =   4210752
      Text            =   "w"
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    L "form load " & Bag1.Color & " " & Bag2.Color & " " & Bag3.Color & " " & Bag4.Color
    Unload Me
End Sub
