VERSION 5.00
Begin VB.Form FrmP 
   Caption         =   "FrmP"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "FrmP"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer Timer1 
      Interval        =   800
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "FrmP"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    Lg "P load"
End Sub
Private Sub Timer1_Timer()
    Dim n As Integer, f As Form
    Timer1.Enabled = False
    Lg "P timer forms " & Forms.Count & " visible " & Me.Visible
    FrmQ.Show 0, Me
    Lg "Q shown, forms " & Forms.Count
    Unload Me
    Lg "P unloaded, forms " & Forms.Count
    For Each f In Forms
        Lg "  form " & f.Name & " visible " & f.Visible
    Next
    n = FreeFile
    Open App.Path & "\expected\p48_modal2.txt" For Output As #n
    Print #n, gLog;
    Print #n, "end"
    Close #n
    End
End Sub
Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Lg "P queryunload " & UnloadMode
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Lg "P unload"
End Sub
