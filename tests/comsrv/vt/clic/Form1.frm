VERSION 5.00
Object = "{5D413BED-A61B-46C4-83CD-67340B44043D}#1.0#0"; "VtC.ocx"
Begin VB.Form Form1
   Caption         =   "VtCliC"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   ScaleHeight     =   2400
   ScaleWidth      =   3000
   Begin VtC.UC1 UC1x
      Height          =   600
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1200
      _ExtentX        =   2117
      _ExtentY        =   1058
   End
   Begin VtC.UC2 UC2x
      Height          =   600
      Left            =   120
      TabIndex        =   1
      Top             =   840
      Width           =   1200
      _ExtentX        =   2117
      _ExtentY        =   1058
   End
   Begin VtC.UC3 UC3x
      Height          =   600
      Left            =   120
      TabIndex        =   2
      Top             =   1560
      Width           =   1200
      _ExtentX        =   2117
      _ExtentY        =   1058
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    On Error Resume Next
    Dim f As Integer, x As Variant
    f = FreeFile
    Open App.Path & "\out-vtc.txt" For Output As #f
    Err.Clear: x = ""
    x = UC1x.A
    Print #f, "UC1.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = UC1x.Z
    Print #f, "UC1.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = UC2x.A
    Print #f, "UC2.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = UC2x.Z
    Print #f, "UC2.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = UC3x.A
    Print #f, "UC3.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = UC3x.Z
    Print #f, "UC3.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim eUC1 As UC1
    Set eUC1 = UC1x.Object
    Err.Clear: x = ""
    x = eUC1.A
    Print #f, "UC1.vt.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = eUC1.Z
    Print #f, "UC1.vt.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim eUC2 As UC2
    Set eUC2 = UC2x.Object
    Err.Clear: x = ""
    x = eUC2.A
    Print #f, "UC2.vt.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = eUC2.Z
    Print #f, "UC2.vt.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim eUC3 As UC3
    Set eUC3 = UC3x.Object
    Err.Clear: x = ""
    x = eUC3.A
    Print #f, "UC3.vt.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = eUC3.Z
    Print #f, "UC3.vt.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim c1 As CI1, c3 As CI3
    Set c1 = UC2x.Object
    Err.Clear: x = ""
    x = c1.M1
    Print #f, "UC2.CI1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Set c3 = UC3x.Object
    Err.Clear: x = ""
    x = c3.M2
    Print #f, "UC3.CI3.M2=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Close #f
End Sub

Private Sub Form_Activate()
    Unload Me
End Sub
