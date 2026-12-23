VERSION 5.00
Object = "{7983BD3B-752A-43EA-9BFF-444BBA1FC293}#5.0#0"; "SimplyVBUnit.Component.ocx"
Begin VB.Form frmTestRunner 
   Caption         =   "Svu"
   ClientHeight    =   5535
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   9450
   LinkTopic       =   "Form1"
   ScaleHeight     =   5535
   ScaleWidth      =   9450
   StartUpPosition =   0  'Manual
   Begin VB.Timer Timer1 
      Interval        =   1000
      Left            =   9000
      Top             =   5040
   End
   Begin SimplyVBComp.UIRunner UIRunner1 
      Height          =   5175
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   9135
      _ExtentX        =   16113
      _ExtentY        =   9128
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
End
Attribute VB_Name = "frmTestRunner"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62b oracle: SimplyVBUnit's UIRunner (SimplyVBUnit.Component.ocx)
Private mTicks As Integer

Private Sub Form_Initialize()
    Call Me.UIRunner1.Init(App)
End Sub

Private Sub Form_Load()
    Open App.Path & "\out-run.txt" For Output As #1
    Print #1, "load"
    AddTest New CMathTests
    Print #1, "added"
End Sub

Private Sub Timer1_Timer()
    mTicks = mTicks + 1
    If mTicks = 2 Then
        Print #1, "run"
        UIRunner1.Run
        Print #1, "ran"
    End If
    If mTicks = 6 Then
        Timer1.Enabled = False
        Close #1
        Unload Me
    End If
End Sub
