VERSION 5.00
Begin VB.Form fc09
   Caption         =   "fc09"
   BorderStyle     =   1
   ClientHeight    =   2309
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2009
   LinkTopic       =   "Form1"
   ScaleHeight     =   2309
   ScaleWidth      =   2009
End
Attribute VB_Name = "fc09"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fc09 1 2009 2309 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fc09 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
