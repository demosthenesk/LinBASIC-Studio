VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "OleFrx"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.OLE OLE1 
      Class           =   "Paint.Picture"
      Height          =   2295
      Left            =   120
      OleObjectBlob   =   "vbsaved.frx":0000
      TabIndex        =   0
      Top             =   120
      Width           =   3000
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62: the OLE object the designer of the Windows IDE inserted (lbaxhost olenew: Paint.Picture from a file) in the
' .frx - VB6 loads it as LinBASIC does
Private Sub Form_Load()
    Dim i As Integer
    Open App.Path & "\out.txt" For Output As #1
    Print #1, "loaded " & OLE1.OLEType & " [" & OLE1.Class & "] " & OLE1.ObjectVerbsCount & " " & OLE1.AppIsRunning
    For i = 0 To OLE1.ObjectVerbsCount - 1
        Print #1, "  verb " & i & " [" & OLE1.ObjectVerbs(i) & "]"
    Next
    Close #1
    Unload Me
End Sub
