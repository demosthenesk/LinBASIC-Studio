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
   Begin PsUc.UC1 UC11 
      Height          =   1200
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2400
      _ExtentX        =   0
      _ExtentY        =   0
      BeginProperty P {C8ADBEDD-C67A-4525-931F-40010AC9E924} 
         X               =   5
         Name            =   "pp"
         D               =   1.25
         BeginProperty Child {C8ADBEDD-C67A-4525-931F-40010AC9E924} 
            X               =   6
         EndProperty
      EndProperty
      BeginProperty Q {C8ADBEDD-C67A-4525-931F-40010AC9E924} 
      EndProperty
      V               =   7
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    Dim p As CPoint
    Set p = UC11.p
    If p Is Nothing Then
        L "Form P Nothing"
    Else
        L "Form P X=" & p.X & " Name=" & p.Name & " D=" & p.D & " Child=" & TypeName(p.Child)
        If Not p.Child Is Nothing Then L "Form P.Child X=" & p.Child.X
    End If
    If Not UC11.Q Is Nothing Then L "Form Q X=" & UC11.Q.X
End Sub
