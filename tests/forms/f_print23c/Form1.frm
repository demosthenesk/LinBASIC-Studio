VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "COMDLG32.OCX"
Begin VB.Form Form1 
   Caption         =   "ShowPrinter test"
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
    Open App.Path & "\expected\f_print23c.txt" For Append As #f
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
    W "start CancelError=" & CD1.CancelError & " PrinterDefault=" & CD1.PrinterDefault & " Flags=&H" & Hex$(CD1.Flags) & _
      " Copies=" & CD1.Copies & " From=" & CD1.FromPage & " To=" & CD1.ToPage & " Min=" & CD1.Min & " Max=" & CD1.Max
    ' 1: plain, OK
    CD1.CancelError = True
    CD1.Copies = 2
    CD1.Min = 1: CD1.Max = 10: CD1.FromPage = 2: CD1.ToPage = 5
    ShowP 1
    ' 2: page numbers + return DC, OK
    CD1.Flags = &H2 Or &H100
    ShowP 2
    ' 3: Cancel with CancelError
    CD1.Flags = 0
    ShowP 3
    ' 4: Print Setup dialog, OK
    CD1.Flags = &H40
    ShowP 4
    ' 5: Cancel without CancelError
    CD1.Flags = 0: CD1.CancelError = False
    ShowP 5
    ' 6: FromPage > Max
    CD1.CancelError = True: CD1.Flags = &H2: CD1.FromPage = 20: CD1.ToPage = 30
    ShowP 6
    W "end"
    Unload Me
End Sub
