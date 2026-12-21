VERSION 5.00
Begin VB.Form fd14
   Caption         =   "fd14"
   BorderStyle     =   0
   ClientHeight    =   2314
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2014
   LinkTopic       =   "Form1"
   ScaleHeight     =   2314
   ScaleWidth      =   2014
End
Attribute VB_Name = "fd14"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fd14 0 2014 2314 0 0 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fd14 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
