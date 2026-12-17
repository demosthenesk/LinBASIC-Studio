VERSION 5.00
Begin VB.UserControl CLabel
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   600
   ScaleWidth      =   1800
   Begin VB.Label lbl
      Caption         =   "C2"
      Height          =   375
      Left            =   60
      TabIndex        =   0
      Top             =   60
      Width           =   1600
   End
End
Attribute VB_Name = "CLabel"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Public Property Get Version() As String
    Version = "C2"
End Property
Public Property Get Caption() As String
    Caption = lbl.Caption
End Property
