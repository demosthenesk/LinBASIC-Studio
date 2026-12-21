VERSION 5.00
Begin VB.Form fd05
   Caption         =   "fd05"
   BorderStyle     =   0
   ClientHeight    =   2305
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2005
   LinkTopic       =   "Form1"
   ScaleHeight     =   2305
   ScaleWidth      =   2005
End
Attribute VB_Name = "fd05"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fd05 0 2005 2305 0 0 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fd05 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
