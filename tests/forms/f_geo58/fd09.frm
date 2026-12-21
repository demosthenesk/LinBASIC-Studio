VERSION 5.00
Begin VB.Form fd09
   Caption         =   "fd09"
   BorderStyle     =   0
   ClientHeight    =   2309
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2009
   LinkTopic       =   "Form1"
   ScaleHeight     =   2309
   ScaleWidth      =   2009
End
Attribute VB_Name = "fd09"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fd09 0 2009 2309 0 0 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fd09 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
