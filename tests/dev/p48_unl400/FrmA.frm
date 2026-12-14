VERSION 5.00
Begin VB.Form FrmA 
   Caption         =   "FrmA"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "FrmA"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.CommandButton cmdClose 
      Caption         =   "Continue"
      Height          =   375
      Left            =   600
      TabIndex        =   0
      Top             =   600
      Width           =   1215
   End
   Begin VB.Timer Timer1 
      Interval        =   300
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "FrmA"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    gRound = gRound + 1
    Lg "A load " & gRound
End Sub
Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Lg "A timer " & gRound & " visible " & Me.Visible
    cmdClose.Value = True
End Sub
Private Sub cmdClose_Click()
    Unload Me
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Lg "A unload " & gRound
    If gRound = 1 Then
        Load FrmB
        FrmB.Show
    End If
End Sub
