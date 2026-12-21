VERSION 5.00
Begin VB.Form fa14
   Caption         =   "fa14"
   ClientHeight    =   2314
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2014
   LinkTopic       =   "Form1"
   ScaleHeight     =   2314
   ScaleWidth      =   2014
End
Attribute VB_Name = "fa14"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa14 2 2014 2314 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa14 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
