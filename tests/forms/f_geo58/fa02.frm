VERSION 5.00
Begin VB.Form fa02
   Caption         =   "fa02"
   ClientHeight    =   2302
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2002
   LinkTopic       =   "Form1"
   ScaleHeight     =   2302
   ScaleWidth      =   2002
End
Attribute VB_Name = "fa02"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa02 2 2002 2302 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa02 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
