VERSION 5.00
Begin VB.UserControl UC2
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1200
   ScaleHeight     =   600
   ScaleWidth      =   1200
End
Attribute VB_Name = "UC2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements CI1

Public Function A() As String
    A = "UC2.A"
End Function

Public Function Z() As String
    Z = "UC2.Z"
End Function

Private Function CI1_M1() As String
    CI1_M1 = "UC2.CI1_M1"
End Function

