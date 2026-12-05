VERSION 5.00
Object = "{CA853B12-9494-439D-A93F-21EB8FB6A7DF}#1.0#0"; "LbCtl1.ocx"
Begin VB.Form Form1
   Caption         =   "OcxCli"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4500
   StartUpPosition =   3  'Windows Default
   Begin LbCtl1.UCDemo UCDemo1
      Height          =   1200
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   2117
      Caption         =   "hello"
      Value           =   5
      BackColor       =   16761024
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 21 oracle: a form of VB6 with the control of LbCtl1.ocx
Private f As Integer
Private evlog As String

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Private Sub Form_Load()
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    P "caption: " & UCDemo1.Caption
    P "value: " & UCDemo1.Value
    P "backcolor: " & Hex(UCDemo1.BackColor)
    P "log: " & UCDemo1.Log
    UCDemo1.Increment 3
    UCDemo1 = 10
    P "value2: " & UCDemo1.Value
    P "usermode: " & UCDemo1.UserModeNow
    P "font: " & UCDemo1.AmbientFont
    P "extender: " & UCDemo1.Name & " " & UCDemo1.Left & " " & UCDemo1.Top & " " & UCDemo1.Visible & " " & TypeName(UCDemo1)
    P "object: " & TypeName(UCDemo1.Object)
    Dim c As Object
    Set c = Controls.Add("LbCtl1.UCDemo", "Dyn1")
    P "dyn: " & c.Caption & " " & c.Object.Log & " " & c.Visible
    P "events: " & evlog
    Close #f
End Sub

Private Sub Form_Activate()
    Unload Me
End Sub

Private Sub UCDemo1_Changed(ByVal NewValue As Long)
    evlog = evlog & "[changed " & NewValue & "]"
End Sub
