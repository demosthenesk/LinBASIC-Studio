VERSION 5.00
Begin VB.Form fd00
   Caption         =   "fd00"
   BorderStyle     =   0
   ClientHeight    =   2300
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2000
   LinkTopic       =   "Form1"
   ScaleHeight     =   2300
   ScaleWidth      =   2000
End
Attribute VB_Name = "fd00"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fd00 0 2000 2300 0 0 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fd00 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
