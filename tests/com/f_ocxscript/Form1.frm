VERSION 5.00
Object = "{0E59F1D2-1FBE-11D0-8FF2-00A0D10038BC}#1.0#0"; "msscript.ocx"
Begin VB.Form Form1 
   Caption         =   "OcxScript"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   2400
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   300
      Left            =   4320
      Top             =   1920
   End
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   1200
      TabIndex        =   0
      Text            =   "abc"
      Top             =   240
      Width           =   2175
   End
   Begin MSScriptControlCtl.ScriptControl SC1 
      Left            =   240
      Top             =   240
      _ExtentX        =   1005
      _ExtentY        =   1005
      AllowUI         =   0   'False
      Timeout         =   5000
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
    Dim c As Control, o As Object
    Open App.Path & "\out.txt" For Output As #1
    Out "TypeName " & TypeName(SC1)
    Out "Saved " & SC1.Language & " " & SC1.AllowUI
    SC1.Tag = "t1"
    Out "Ext " & SC1.Name & " " & SC1.Tag & " " & SC1.Parent.Name & " " & TypeName(SC1.Object)
    Set o = SC1
    On Error Resume Next
    Out "Left " & o.Left
    Out "LeftErr " & Err.Number
    Err.Clear
    o.Visible = True
    Out "VisErr " & Err.Number
    Err.Clear
    o.Top = 5
    Out "TopErr " & Err.Number
    Err.Clear
    Out "Width " & o.Width
    Out "WidthErr " & Err.Number
    Err.Clear
    o.Move 1, 2
    Out "MoveErr " & Err.Number
    Err.Clear
    On Error GoTo 0
    SC1.AddCode "Function Sq(x)" & vbCrLf & "Sq = x * x" & vbCrLf & "End Function"
    Out "Eval " & SC1.Eval("Sq(7) + 1")
    Out "Run " & SC1.Run("Sq", 5)
    SC1.AddObject "Box", Text1
    SC1.ExecuteStatement "Box.Text = Box.Text & ""def"" "
    Out "Text " & Text1.Text
    Out "Modules " & SC1.Modules.Count & " " & SC1.Procedures.Count & " " & SC1.Procedures(1).Name
    On Error Resume Next
    SC1.ExecuteStatement "y = 1 / 0"
    Out "Err " & Err.Number & " " & Err.Description & " | " & SC1.Error.Number & " " & SC1.Error.Line
    Err.Clear
    SC1.Language = "NoSuchLanguage"
    Out "Err2 " & Err.Number & " " & SC1.Language
    Err.Clear
    On Error GoTo 0
    SC1.Reset
    Out "Reset " & SC1.Procedures.Count
    For Each c In Controls
        Out "ctl " & c.Name & " " & TypeName(c)
    Next
End Sub

Private Sub SC1_Error()
    Out "  ev Error " & SC1.Error.Number & " " & SC1.Error.Description
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Out "end"
    Close #1
    If Command$ <> "hold" Then Unload Me
End Sub
