VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "COMDLG32.OCX"
Begin VB.Form Form1 
   Caption         =   "ShowPrinter test 5"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   500
      Left            =   2400
      Top             =   900
   End
   Begin MSComDlg.CommonDialog CD1 
      Left            =   240
      Top             =   240
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   393216
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Sub W(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_print23d.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Sub Report(ByVal tag As String)
    W tag & " Copies=" & CD1.Copies & " From=" & CD1.FromPage & " To=" & CD1.ToPage & " Min=" & CD1.Min & " Max=" & CD1.Max & _
      " Flags=&H" & Hex$(CD1.Flags) & " hDC<>0=" & (CD1.hDC <> 0) & " PrinterDefault=" & CD1.PrinterDefault
    W tag & " Printer: " & Printer.DeviceName & " Copies=" & Printer.Copies & " O=" & Printer.Orientation & " PS=" & Printer.PaperSize
End Sub

Sub ShowP(ByVal n As Integer)
    On Error GoTo E
    W "show " & n
    CD1.ShowPrinter
    W "back " & n & " ok"
    Report "r" & n
    Exit Sub
E:
    W "back " & n & " ERR " & Err.Number & " " & Err.Description
    Report "e" & n
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    W "start O=" & CD1.Orientation & " Printer.O=" & Printer.Orientation & " W=" & Printer.Width
    CD1.CancelError = True
    CD1.Flags = &H40
    ShowP 1
    W "after1 CD.O=" & CD1.Orientation & " Printer.O=" & Printer.Orientation & " W=" & Printer.Width & " H=" & Printer.Height
    CD1.PrinterDefault = False
    ShowP 2
    W "after2 CD.O=" & CD1.Orientation & " Printer.O=" & Printer.Orientation & " W=" & Printer.Width
    CD1.PrinterDefault = True
    CD1.Orientation = 1
    CD1.Flags = &H40
    ShowP 3
    W "after3 CD.O=" & CD1.Orientation & " Printer.O=" & Printer.Orientation & " W=" & Printer.Width
    W "end"
    Unload Me
End Sub
