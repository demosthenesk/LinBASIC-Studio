VERSION 5.00
Begin VB.Form fc07
   Caption         =   "fc07"
   BorderStyle     =   1
   ClientHeight    =   2307
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2007
   LinkTopic       =   "Form1"
   ScaleHeight     =   2307
   ScaleWidth      =   2007
End
Attribute VB_Name = "fc07"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fc07 1 2007 2307 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fc07 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
