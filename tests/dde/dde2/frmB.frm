VERSION 5.00
Begin VB.Form frmB
   Caption         =   "B"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   3000
   LinkTopic       =   "B"
   ScaleHeight     =   1000
   ScaleWidth      =   3000
   Begin VB.TextBox txtB
      Height          =   315
      Left            =   120
      TabIndex        =   0
      Text            =   "bee"
      Top             =   120
      Width           =   1500
   End
End
Attribute VB_Name = "frmB"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_LinkOpen(Cancel As Integer)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\srv.txt" For Append As #f
    Print #f, "B linkopen " & Cancel
    Close #f
End Sub
