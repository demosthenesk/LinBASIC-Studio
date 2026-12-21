VERSION 5.00
Begin VB.Form fb2
   Caption         =   "fb2"
   ClientHeight    =   2316
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3624
   LinkTopic       =   "Form1"
   ScaleHeight     =   2316
   ScaleWidth      =   3624
End
Attribute VB_Name = "fb2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fb2 2 3624 2316 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fb2 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
