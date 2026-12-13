VERSION 2.00
Begin Form Form2 
   Caption         =   "VBX Form"
   ClientHeight    =   4740
   ClientLeft      =   1260
   ClientTop       =   1545
   ClientWidth     =   6915
   Height          =   5145
   Left            =   1200
   LinkTopic       =   "Form2"
   ScaleHeight     =   4740
   ScaleWidth      =   6915
   Top             =   1200
   Width           =   7035
   Begin SSPanel SSPanel1 
      Caption         =   "3D Panel"
      Font3D          =   2  'Raised w/heavy shading
      ForeColor       =   &H00000000&
      Height          =   615
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2655
      Begin SSCheck SSCheck1 
         Caption         =   "3D check"
         Font3D          =   0  'None
         ForeColor       =   &H00000000&
         Height          =   255
         Left            =   120
         TabIndex        =   1
         Top             =   180
         Value           =   -1  'True
         Width           =   1335
      End
   End
   Begin SSCommand SSCommand1 
      Caption         =   "3D button"
      Font3D          =   0  'None
      Height          =   495
      Left            =   3120
      TabIndex        =   2
      Top             =   240
      Width           =   1455
   End
   Begin Grid Grid1 
      Cols            =   4
      Height          =   1215
      Left            =   240
      Rows            =   5
      TabIndex        =   3
      Top             =   1080
      Width           =   3015
   End
   Begin SpinButton Spin1 
      Height          =   495
      Left            =   3480
      Top             =   1080
      Width           =   255
   End
   Begin Gauge Gauge1 
      ForeColor       =   &H00FF0000&
      Height          =   375
      InnerBottom     =   2
      InnerLeft       =   2
      InnerRight      =   2
      InnerTop        =   2
      Left            =   3960
      Max             =   200
      Style           =   0  'Horizontal Bar
      Top             =   1080
      Value           =   50
      Width           =   2535
   End
   Begin MaskEdBox MaskEdBox1 
      Height          =   375
      Left            =   240
      Mask            =   "###-####"
      PromptChar      =   "_"
      TabIndex        =   4
      Top             =   2520
      Width           =   1695
   End
   Begin MSComm MSComm1 
      Interval        =   1000
      Left            =   2400
      Settings        =   "2400,n,8,1"
      Top             =   2520
   End
   Begin CommonDialog CMDialog1 
      DialogTitle     =   "Pick one"
      Filter          =   "Text (*.txt)|*.txt"
      Left            =   3000
      Top             =   2520
   End
   Begin Outline Outline1 
      Height          =   1215
      Left            =   3720
      TabIndex        =   5
      Top             =   2520
      Width           =   2775
   End
   Begin OLE OLE1 
      Height          =   735
      Left            =   240
      TabIndex        =   6
      Top             =   3240
      Width           =   1695
   End
   Begin FooBox FooBox1 
      Caption         =   "foo"
      FooLevel        =   3
      Height          =   735
      Left            =   2160
      TabIndex        =   7
      Top             =   3840
      Width           =   1335
   End
End
Sub SSCommand1_Click ()
    SSPanel1.Caption = "clicked"
End Sub
