VERSION 5.00
Object = "{3B7C8863-D78F-101B-B9B5-04021C009402}#1.2#0"; "RICHTX32.OCX"
Begin VB.Form Form1 
   Caption         =   "RtfFont"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   6000
   StartUpPosition =   3  'Windows Default
   Begin RichTextLib.RichTextBox R1
      Height          =   615
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1095
      _ExtentX        =   1931
      _ExtentY        =   1085
      _Version        =   393217
      ScrollBars      =   0
   End
   Begin RichTextLib.RichTextBox R2
      Height          =   615
      Left            =   1500
      TabIndex        =   1
      Top             =   120
      Width           =   2400
      _ExtentX        =   4233
      _ExtentY        =   1085
      _Version        =   393217
      ScrollBars      =   0
   End
   Begin RichTextLib.RichTextBox R3
      Height          =   1500
      Left            =   120
      TabIndex        =   2
      Top             =   900
      Width           =   1095
      _ExtentX        =   1931
      _ExtentY        =   2646
      _Version        =   393217
      ScrollBars      =   0
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' The names of the fonts of a RichTextBox as the program gave them (LinBASIC draws MS Sans Serif and MS Shell Dlg
' with Microsoft Sans Serif on Windows, as Windows 7's GDI does for VB6), and GetLineFromChar of a text that wraps,
' asked in Form_Load before the form is shown.
Dim F As Integer

Private Sub Out(ByVal s As String)
    Print #F, s
End Sub

Private Sub Form_Load()
    Dim s As String
    F = FreeFile
    Open App.Path & "\expected\f_rtffont.txt" For Output As #F
    R1.TextRTF = "{\rtf1\ansi\deff0{\fonttbl{\f0\fnil MS Sans Serif;}}" & vbCrLf & "\viewkind4\uc1\pard\f0\fs17 RichTextBox1" & vbCrLf & "\par }" & vbCrLf
    R1.SelStart = 0
    Out "R1 Font=" & R1.Font.Name & " " & R1.Font.Size & " SelFontName=" & R1.SelFontName & " SelFontSize=" & R1.SelFontSize
    Out "R1 fonttbl has MS Sans Serif: " & (InStr(R1.TextRTF, "MS Sans Serif;") > 0)
    Out "R1 fonttbl has Microsoft Sans Serif: " & (InStr(R1.TextRTF, "Microsoft Sans Serif") > 0)
    R2.Text = "one two three"
    R2.SelStart = 0: R2.SelLength = 3
    R2.SelFontName = "MS Shell Dlg"
    Out "R2 SelFontName=" & R2.SelFontName
    R2.SelStart = 4: R2.SelLength = 3
    Out "R2 default SelFontName=" & R2.SelFontName & " Font=" & R2.Font.Name
    R2.SelStart = 0: R2.SelLength = 0
    s = R2.TextRTF
    Out "R2 fonttbl has MS Shell Dlg: " & (InStr(s, "MS Shell Dlg;") > 0)
    R3.Text = "The quick brown fox jumps over the lazy dog"
    Out "R3 wraps in Form_Load: " & (R3.GetLineFromChar(Len(R3.Text) - 1) > 0)
    Out "R3 first char line: " & R3.GetLineFromChar(0)
    Me.Font.Name = "MS Sans Serif"
    Out "Form Font=" & Me.Font.Name & " " & Me.Font.Size
    Me.Font.Name = "MS Shell Dlg"
    Out "Form Font=" & Me.Font.Name & " " & Me.Font.Size
    Close #F
    Unload Me
End Sub
