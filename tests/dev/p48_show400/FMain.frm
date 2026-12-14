VERSION 5.00
Begin VB.Form FMain 
   Caption         =   "FMain"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "FMain"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer Timer1 
      Interval        =   200
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "FMain"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 48 oracle: Show vbModal of a form already shown modeless (PSC duane-a-newman scrolling credits)
Private Sub Timer1_Timer()
    Dim n As Integer
    Timer1.Enabled = False
    n = FreeFile
    Open App.Path & "\expected\p48_show400.txt" For Output As #n
    F2.Show
    On Error Resume Next
    F2.Show vbModal
    Print #n, "show modal of a visible form: " & Err.Number & " " & Err.Description
    Err.Clear
    F2.Hide
    F2.Tag = "hidden"
    Print #n, "end"
    Close #n
    Unload F2
    Unload Me
End Sub
