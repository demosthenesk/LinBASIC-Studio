VERSION 5.00
Begin VB.Form fa03
   Caption         =   "fa03"
   ClientHeight    =   2303
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2003
   LinkTopic       =   "Form1"
   ScaleHeight     =   2303
   ScaleWidth      =   2003
End
Attribute VB_Name = "fa03"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fa03 2 2003 2303 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fa03 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
