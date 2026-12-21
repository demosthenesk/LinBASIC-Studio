VERSION 5.00
Begin VB.Form fa06
   Caption         =   "fa06"
   ClientHeight    =   2306
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2006
   LinkTopic       =   "Form1"
   ScaleHeight     =   2306
   ScaleWidth      =   2006
End
Attribute VB_Name = "fa06"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa06 2 2006 2306 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa06 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
