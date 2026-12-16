VERSION 5.00
Object = "{DDDCCBD4-A6CD-434C-8CC7-CAEDF8851843}#1.0#0"; "LicCtl.ocx"
Begin VB.Form Form1 
   Caption         =   "LicHost"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   3600
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   3600
   StartUpPosition =   3  'Windows Default
   Begin LicLib.LicCtl LicCtl1 
      Height          =   735
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2895
      _ExtentX        =   5106
      _ExtentY        =   1296
      Caption         =   "from the form"
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-LIC: the licensed control on a form; out.txt says whether it was made (its Caption from the .frm)

Private Sub Form_Load()
    Dim f As Integer, s As String
    On Error Resume Next
    s = LicCtl1.Caption
    If Err.Number <> 0 Then s = "fail " & Err.Number
    On Error GoTo 0
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Print #f, "caption=" & s
    Close #f
    Unload Me
End Sub
