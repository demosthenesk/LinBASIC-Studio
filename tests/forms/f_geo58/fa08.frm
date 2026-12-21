VERSION 5.00
Begin VB.Form fa08
   Caption         =   "fa08"
   ClientHeight    =   2308
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2008
   LinkTopic       =   "Form1"
   ScaleHeight     =   2308
   ScaleWidth      =   2008
End
Attribute VB_Name = "fa08"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa08 2 2008 2308 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa08 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
