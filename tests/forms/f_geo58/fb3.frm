VERSION 5.00
Begin VB.Form fb3
   Caption         =   "fb3"
   ClientHeight    =   7560
   ClientLeft      =   108
   ClientTop       =   456
   ClientWidth     =   9864
   LinkTopic       =   "Form1"
   ScaleHeight     =   7560
   ScaleWidth      =   9864
End
Attribute VB_Name = "fb3"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fb3 2 9864 7560 108 456 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fb3 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
