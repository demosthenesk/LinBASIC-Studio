VERSION 5.00
Begin VB.Form fc10
   Caption         =   "fc10"
   BorderStyle     =   1
   ClientHeight    =   2310
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2010
   LinkTopic       =   "Form1"
   ScaleHeight     =   2310
   ScaleWidth      =   2010
End
Attribute VB_Name = "fc10"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fc10 1 2010 2310 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fc10 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
