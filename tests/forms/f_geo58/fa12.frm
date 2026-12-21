VERSION 5.00
Begin VB.Form fa12
   Caption         =   "fa12"
   ClientHeight    =   2312
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2012
   LinkTopic       =   "Form1"
   ScaleHeight     =   2312
   ScaleWidth      =   2012
End
Attribute VB_Name = "fa12"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa12 2 2012 2312 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa12 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
