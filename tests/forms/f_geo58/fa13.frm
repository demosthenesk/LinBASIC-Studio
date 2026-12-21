VERSION 5.00
Begin VB.Form fa13
   Caption         =   "fa13"
   ClientHeight    =   2313
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2013
   LinkTopic       =   "Form1"
   ScaleHeight     =   2313
   ScaleWidth      =   2013
End
Attribute VB_Name = "fa13"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa13 2 2013 2313 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa13 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
