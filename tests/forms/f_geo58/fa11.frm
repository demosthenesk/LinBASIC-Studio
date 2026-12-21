VERSION 5.00
Begin VB.Form fa11
   Caption         =   "fa11"
   ClientHeight    =   2311
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2011
   LinkTopic       =   "Form1"
   ScaleHeight     =   2311
   ScaleWidth      =   2011
End
Attribute VB_Name = "fa11"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa11 2 2011 2311 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa11 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
