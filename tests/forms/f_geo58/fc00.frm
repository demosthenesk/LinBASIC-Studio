VERSION 5.00
Begin VB.Form fc00
   Caption         =   "fc00"
   BorderStyle     =   1
   ClientHeight    =   2300
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2000
   LinkTopic       =   "Form1"
   ScaleHeight     =   2300
   ScaleWidth      =   2000
End
Attribute VB_Name = "fc00"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fc00 1 2000 2300 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fc00 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
