VERSION 5.00
Begin VB.Form Form2
   Caption         =   "Form2"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   400
   ClientWidth     =   3500
   LinkTopic       =   "Form2"
   ScaleHeight     =   1500
   ScaleWidth      =   3500
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1
      Interval        =   200
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "Form2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Mode As Integer

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    If Mode = 0 Then
        WriteLog "3 in modal Form2: Form1.Enabled " & Form1.Enabled & ", Form1 enabled " & En(Form1.hWnd) & ", Form2 enabled " & En(Me.hWnd)
        WriteLog "4 owner is Form1 " & (GetWindow(Me.hWnd, GW_OWNER) = Form1.hWnd)
        On Error Resume Next
        Form3.Show
        WriteLog "5 Form3.Show while modal: " & Err.Number & " " & Err.Description & ", Form3 loaded " & IsLoaded("Form3")
        Err.Clear
        On Error GoTo 0
        If IsLoaded("Form3") Then Unload Form3
        Form4.Show vbModal, Me
        WriteLog "7 after Form4: Form2 enabled " & En(Me.hWnd) & ", Form1 enabled " & En(Form1.hWnd)
    Else
        WriteLog "9 Form2 without owner: owner is Form1 " & (GetWindow(Me.hWnd, GW_OWNER) = Form1.hWnd) & ", Form1 enabled " & En(Form1.hWnd) & ", Form2 enabled " & En(Me.hWnd)
    End If
    Unload Me
End Sub
