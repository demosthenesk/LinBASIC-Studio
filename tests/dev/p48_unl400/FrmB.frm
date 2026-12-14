VERSION 5.00
Begin VB.Form FrmB 
   Caption         =   "FrmB"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "FrmB"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer Timer1 
      Interval        =   300
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "FrmB"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    Dim t As Single
    Lg "B load"
    Me.Show
    Me.Refresh
    t = Timer
    Do While Timer < t + 1.5
        DoEvents
    Loop
    Lg "B load end"
End Sub
Private Sub Timer1_Timer()
    Dim n As Integer, f As Form
    Timer1.Enabled = False
    Lg "B timer forms " & Forms.Count
    For Each f In Forms
        Lg "  form " & f.Name & " visible " & f.Visible
    Next
    On Error Resume Next
    FrmA.Show vbModal, Me
    Lg "B after modal err " & Err.Number & " " & Err.Description
    n = FreeFile
    Open App.Path & "\expected\p48_unl400.txt" For Output As #n
    Print #n, gLog;
    Print #n, "end"
    Close #n
    End
End Sub
