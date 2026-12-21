VERSION 5.00
Begin VB.Form fc14
   Caption         =   "fc14"
   BorderStyle     =   1
   ClientHeight    =   2314
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2014
   LinkTopic       =   "Form1"
   ScaleHeight     =   2314
   ScaleWidth      =   2014
End
Attribute VB_Name = "fc14"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    G_Out "fc14 1 2014 2314 60 345 load " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
Private Sub Form_Resize()
    G_Out "fc14 resize " & ScaleWidth & " " & ScaleHeight & " " & Width & " " & Height
End Sub
