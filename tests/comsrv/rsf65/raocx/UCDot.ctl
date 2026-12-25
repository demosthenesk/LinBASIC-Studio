VERSION 5.00
Begin VB.UserControl UCDot 
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   900
   ScaleHeight     =   600
   ScaleWidth      =   900
End
Attribute VB_Name = "UCDot"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Public Event Clicked()

Public Property Get Value() As Long
    Value = 1
End Property

Private Sub UserControl_Click()
    RaiseEvent Clicked
End Sub
