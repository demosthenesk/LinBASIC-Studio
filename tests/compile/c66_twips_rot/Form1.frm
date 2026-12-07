VERSION 5.00
Begin VB.Form Form1
   Caption         =   "twips"
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   8000
   ScaleHeight     =   6000
   ScaleWidth      =   8000
   Begin VB.PictureBox P1
      Height          =   3000
      Left            =   3000
      ScaleHeight     =   196
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   263
      TabIndex        =   1
      Top             =   120
      Width           =   4000
      Begin VB.CommandButton C2
         Caption         =   "C2"
         Height          =   30
         Left            =   10
         TabIndex        =   2
         Top             =   10
         Width           =   60
      End
   End
   Begin VB.CommandButton C1
      Caption         =   "C1"
      Height          =   495
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1215
   End
End
Attribute VB_Name = "Form1"
Option Explicit
Private Sub Show1(ByVal s As String, c As Control)
    Log s & " " & c.Left & " " & c.Top & " " & c.Width & " " & c.Height
End Sub
Private Sub Form_Load()
    Dim v As Variant, ok As Boolean
    Show1 "start", C1
    C1.Left = 100.7: C1.Top = 200.2: C1.Width = 1000.5: C1.Height = 401.5
    Show1 "frac", C1
    C1.Left = 100.5: C1.Top = 101.5: C1.Width = 1002.5: C1.Height = 403.5
    Show1 "half", C1
    C1.Move 7.3, 8.6, 1234.5, 299.5
    Show1 "move", C1
    C1.Left = -10.5: C1.Top = -11.5
    Show1 "neg", C1
    Log "type " & TypeName(C1.Left) & " " & VarType(C1.Width)
    Log "p1 " & P1.ScaleWidth & " " & P1.ScaleHeight
    Show1 "p2 start", C2
    C2.Left = 10.4: C2.Top = 10.5: C2.Width = 60.6: C2.Height = 30.3
    Show1 "p2 px", C2
    C2.Move 3.3, 4.7, 21.49, 22.51
    Show1 "p2 move", C2
    P1.ScaleMode = vbInches
    Show1 "p2 inch", C2
    C2.Left = 0.123456: C2.Top = 0.0711
    Show1 "p2 inch set", C2
    P1.ScaleMode = vbMillimeters
    C2.Left = 3.33: C2.Width = 12.345
    Show1 "p2 mm", C2
    Log "mm " & P1.ScaleWidth & " " & P1.ScaleHeight & " " & ScaleX(1, vbMillimeters, vbTwips) & " " & ScaleX(1000, vbTwips, vbMillimeters) & " " & P1.ScaleX(189, vbTwips, vbMillimeters) & " " & P1.ScaleX(3.33, vbMillimeters, vbTwips)
    P1.ScaleMode = vbCentimeters
    Log "cm " & C2.Left & " " & C2.Width & " " & P1.ScaleWidth
    P1.ScaleMode = vbPoints
    Log "pt " & C2.Left & " " & C2.Width & " " & P1.ScaleWidth
    P1.ScaleMode = vbCharacters
    Log "ch " & C2.Left & " " & C2.Top & " " & P1.ScaleWidth & " " & P1.ScaleHeight
    P1.Scale (0, 0)-(1000, 1000)
    C2.Left = 333.33: C2.Top = 77.77: C2.Width = 123.456: C2.Height = 155.55
    Show1 "p2 user", C2
    P1.ScaleMode = vbTwips
    Show1 "p2 twips", C2
    ScaleMode = vbPixels
    C1.Left = 5.5: C1.Top = 6.4: C1.Width = 80.6: C1.Height = 20.5
    Show1 "form px", C1
    ScaleMode = vbTwips
    Show1 "form twips", C1
    Log "rot " & RegPrivate()
    Log "done"
    Unload Me
End Sub
