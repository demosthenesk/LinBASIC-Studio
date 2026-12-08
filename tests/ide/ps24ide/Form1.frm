VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4500
   StartUpPosition =   3  'Windows Default
   Begin PsIde.UC1 UC11 
      Height          =   1200
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2400
      _ExtentX        =   4233
      _ExtentY        =   2117
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "/out.txt" For Output As #f
    If UC11.P Is Nothing Then
        Print #f, "Nothing"
    Else
        Print #f, UC11.P.X; UC11.P.Name; UC11.P.Child.X
    End If
    Close #f
End Sub
