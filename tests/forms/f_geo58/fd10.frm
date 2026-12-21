VERSION 5.00
Begin VB.Form fd10
   Caption         =   "fd10"
   BorderStyle     =   0
   ClientHeight    =   2310
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2010
   LinkTopic       =   "Form1"
   ScaleHeight     =   2310
   ScaleWidth      =   2010
End
Attribute VB_Name = "fd10"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fd10 0 2010 2310 0 0 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fd10 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
