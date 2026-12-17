VERSION 5.00
Begin VB.UserControl CtlTr 
   BackStyle       =   0  'Transparent
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   1200
   ScaleWidth      =   2400
   Begin VB.CommandButton cmdB 
      Caption         =   "B"
      Height          =   495
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   615
   End
End
Attribute VB_Name = "CtlTr"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit

Public Property Get Report() As String
    Report = "backstyle=" & UserControl.BackStyle & " back=" & Hex$(UserControl.BackColor)
End Property
