VERSION 5.00
Begin VB.UserControl UC3
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1200
   ScaleHeight     =   600
   ScaleWidth      =   1200
End
Attribute VB_Name = "UC3"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements CI1
Implements CI3

Public Event E3()

Public Function A() As String
    A = "UC3.A"
End Function

Private Function CI1_M1() As String
    CI1_M1 = "UC3.CI1_M1"
End Function

Private Function CI3_M1() As String
    CI3_M1 = "UC3.CI3_M1"
End Function

Private Function CI3_M2() As String
    CI3_M2 = "UC3.CI3_M2"
End Function

Private Function CI3_M3() As String
    CI3_M3 = "UC3.CI3_M3"
End Function

Public Function Z() As String
    Z = "UC3.Z"
End Function

