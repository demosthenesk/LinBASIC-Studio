VERSION 5.00
Begin VB.Form F
   AutoRedraw      =   -1  'True
   Caption         =   "F"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   2500
   ScaleMode       =   3  'Pixel
End
Attribute VB_Name = "F"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    Dim f As Integer
    Cls
    f = FreeFile
    Open App.Path & "\expected\f_theme27d.txt" For Output As #f
    Print #f, "BackColor "; Hex$(Me.BackColor)
    Print #f, "Point "; Point(10, 10)
    Close #f
    Unload Me
End Sub
