VERSION 5.00
Begin VB.Form fa01
   Caption         =   "fa01"
   ClientHeight    =   2301
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2001
   LinkTopic       =   "Form1"
   ScaleHeight     =   2301
   ScaleWidth      =   2001
End
Attribute VB_Name = "fa01"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa01 2 2001 2301 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa01 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
