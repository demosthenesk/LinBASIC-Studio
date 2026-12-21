VERSION 5.00
Begin VB.Form fc05
   Caption         =   "fc05"
   BorderStyle     =   1
   ClientHeight    =   2305
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2005
   LinkTopic       =   "Form1"
   ScaleHeight     =   2305
   ScaleWidth      =   2005
End
Attribute VB_Name = "fc05"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fc05 1 2005 2305 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fc05 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
