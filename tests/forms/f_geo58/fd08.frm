VERSION 5.00
Begin VB.Form fd08
   Caption         =   "fd08"
   BorderStyle     =   0
   ClientHeight    =   2308
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2008
   LinkTopic       =   "Form1"
   ScaleHeight     =   2308
   ScaleWidth      =   2008
End
Attribute VB_Name = "fd08"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fd08 0 2008 2308 0 0 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fd08 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
