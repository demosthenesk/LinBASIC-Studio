VERSION 5.00
Begin VB.Form fa04
   Caption         =   "fa04"
   ClientHeight    =   2304
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2004
   LinkTopic       =   "Form1"
   ScaleHeight     =   2304
   ScaleWidth      =   2004
End
Attribute VB_Name = "fa04"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa04 2 2004 2304 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa04 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
