VERSION 5.00
Object = "{8E27C92E-1264-101C-8A2F-040224009C02}#7.0#0"; "MSCAL.OCX"
Object = "{0E59F1D2-1FBE-11D0-8FF2-00A0D10038BC}#1.0#0"; "msscript.ocx"
Begin VB.Form Form1 
   Caption         =   "OcxAdd"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   300
      Left            =   4320
      Top             =   3120
   End
   Begin MSACAL.Calendar Calendar1 
      Height          =   1500
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2000
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Sub Form_Load()
    Dim c As Object, s As Object
    Open App.Path & "\out.txt" For Output As #1
    Out "Placed " & (Calendar1.Year = Year(Date)) & " " & (Calendar1.Month = Month(Date)) & " " & Calendar1.ShowTitle & " " & Calendar1.Width & " " & Calendar1.Height
    Set c = Controls.Add("MSCAL.Calendar", "cal2")
    Out "Added " & TypeName(c) & " " & c.Name & " " & c.Visible & " " & (c.Object.Year = Year(Date)) & " " & c.Object.ShowTitle & " " & TypeName(c.Object)
    On Error Resume Next
    Out "Direct " & c.Year
    Out "DirectErr " & Err.Number
    Err.Clear
    On Error GoTo 0
    Out "Size " & c.Width & " " & c.Height & " " & c.Left & " " & c.Top
    c.Move 2200, 120, 2400, 1800
    c.Visible = True
    c.Object.Year = 1999
    Out "Moved " & c.Left & " " & c.Width & " " & c.Visible & " " & c.Object.Year & " " & Controls.Count
    Set s = Controls.Add("MSScriptControl.ScriptControl", "sc2")
    Out "Script " & TypeName(s) & " " & TypeName(s.Object) & " " & Controls.Count
    On Error Resume Next
    Out "DirectEval " & s.Eval("1 + 1")
    Out "DirectEvalErr " & Err.Number
    Err.Clear
    Out "DirectLang " & s.Language
    Out "DirectLangErr " & Err.Number
    Err.Clear
    Out "ObjLang [" & s.Object.Language & "]"
    s.Object.Language = "VBScript"
    Out "ObjEval " & s.Object.Eval("2 * 3")
    On Error GoTo 0
    On Error Resume Next
    Set s = Controls.Add("No.Such.Control", "x3")
    Out "Bad " & Err.Number
    Err.Clear
    Controls.Remove "cal2"
    Out "Removed " & Err.Number & " " & Controls.Count
    On Error GoTo 0
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Out "end"
    Close #1
    If Command$ <> "hold" Then Unload Me
End Sub
