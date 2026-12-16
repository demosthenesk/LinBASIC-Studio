VERSION 5.00
Object = "{2BF72F7D-D367-4712-9146-5533EF3E691A}#1.2#0"; "FraPlus1.ocx"
Object = "{5E9F3226-46BC-451C-9F1D-37A983DB9A2E}#2.1#0"; "ScBrPls1.ocx"
Begin VB.Form Form1 
   Caption         =   "Probe"
   ClientHeight    =   4200
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   4200
   ScaleWidth      =   6000
   Begin FramePlusCtl.FramePlus fra1 
      Height          =   1500
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2700
      _ExtentX        =   4763
      _ExtentY        =   2646
      ShowCheckbox    =   -1  'True
      Caption         =   "Frame &One"
      Begin VB.CommandButton Command1 
         Caption         =   "Command1"
         Height          =   375
         Left            =   240
         TabIndex        =   1
         Top             =   600
         Width           =   1215
      End
   End
   Begin FramePlusCtl.FramePlus fra2 
      Height          =   1500
      Left            =   3000
      TabIndex        =   2
      Top             =   120
      Width           =   2700
      _ExtentX        =   4763
      _ExtentY        =   2646
      Caption         =   "Two"
   End
   Begin ScrollbarPlusCtl.ScrollbarPlus sb1 
      Height          =   255
      Left            =   120
      TabIndex        =   3
      Top             =   1800
      Width           =   2700
      _ExtentX        =   4763
      _ExtentY        =   450
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim f As Integer
Dim CancelNext As Boolean

Private Sub L(ByVal s As String)
    Print #f, s
End Sub

Private Sub fra1_Check(Checked As Boolean, Cancel As Boolean)
    L "fra1_Check " & Checked & " " & Cancel
    If CancelNext Then Cancel = True
End Sub
Private Sub fra1_AfterCheck(ByVal Checked As Boolean)
    L "fra1_AfterCheck " & Checked
End Sub
Private Sub fra1_Click()
    L "fra1_Click"
End Sub
Private Sub fra1_DblClick()
    L "fra1_DblClick"
End Sub
Private Sub fra1_ContextClick()
    L "fra1_ContextClick"
End Sub
Private Sub fra1_Resize(ByVal NewWidth As Long, ByVal NewHeight As Long)
    L "fra1_Resize " & NewWidth & " " & NewHeight
End Sub
Private Sub sb1_Change(ByVal Value As Long)
    L "sb1_Change " & Value & " " & sb1.Value
End Sub
Private Sub sb1_Scroll(ByVal Value As Long)
    L "sb1_Scroll " & Value
End Sub

Private Sub Form_Load()
    f = FreeFile
    Open App.Path & "\expected\f_frameplus.txt" For Output As #f
    On Error Resume Next
    With fra1
        L "fra Style=" & .Style & " Alignment=" & .Alignment & " BorderStyle=" & .BorderStyle & " Appearance=" & .Appearance & " BackStyle=" & .BackStyle
        L "fra BPA=" & .BackgroundPictureAlignment & " Checked=" & .Checked & " ShowCheckbox=" & .ShowCheckbox & " ACM=" & .AutoChildManagement & " UseMnemonic=" & .UseMnemonic
        L "fra BackColor=" & Hex(.BackColor) & " Grad=" & Hex(.BackColorGradient) & " Mask=" & Hex(.MaskColor) & " Theme=" & Hex(.ThemeColor) & " Fore=" & Hex(.ForeColor)
        L "fra Hi=" & Hex(.HighlightColor) & " HiDk=" & Hex(.HighlightDkColor) & " Sh=" & Hex(.ShadowColor) & " ShDk=" & Hex(.ShadowDkColor) & " UVS=" & .UseVisualStyles & " RTL=" & .RightToLeft
        L "fra Caption=" & .Caption & " Enabled=" & .Enabled
    End With
    L "fra2 Style=" & fra2.Style & " ShowCheckbox=" & fra2.ShowCheckbox & " Checked=" & fra2.Checked
    Err.Clear: fra1.Style = 9: L "Style=9 err " & Err.Number & " -> " & fra1.Style
    Err.Clear: fra1.Alignment = 3: L "Alignment=3 err " & Err.Number
    Err.Clear: fra1.BorderStyle = 12: L "BorderStyle=12 err " & Err.Number
    Err.Clear: fra1.BackgroundPictureAlignment = 11: L "BPA=11 err " & Err.Number
    Err.Clear: fra1.Style = 2: L "Style=2 err " & Err.Number & " -> " & fra1.Style
    fra1.Style = 1
    Err.Clear
    L "set Checked False"
    fra1.Checked = False
    L "after: Checked=" & fra1.Checked & " Command1.Enabled=" & Command1.Enabled & " err " & Err.Number
    fra1.Checked = True
    fra1.AutoChildManagement = False
    fra1.Checked = False
    L "ACM off: Command1.Enabled=" & Command1.Enabled
    fra1.Checked = True: fra1.AutoChildManagement = True
    Err.Clear: fra1.InvokeEvent 0: L "InvokeEvent 0 err " & Err.Number
    Err.Clear: fra1.InvokeEvent 1: L "InvokeEvent 1 err " & Err.Number
    Err.Clear: fra1.InvokeEvent 2: L "InvokeEvent 2 err " & Err.Number
    Err.Clear: fra1.InvokeEvent 7: L "InvokeEvent 7 err " & Err.Number
    Err.Clear: fra1.InvokeEvent 3: L "InvokeEvent 3 err " & Err.Number
    Err.Clear: fra1.Width = 3000: L "Width set err " & Err.Number
    With sb1
        L "sb Min=" & .Min & " Max=" & .Max & " Value=" & .Value & " Small=" & .SmallChange & " Large=" & .LargeChange & " Orient=" & .Orientation & " App=" & .Appearance
        L "sb UVS=" & .UseVisualStyles & " AutoSize=" & .AutoSize & " Silent=" & .SilentErrors & " Redraw=" & .Redraw & " Enabled=" & .Enabled
        Err.Clear: .Value = 50: L "Value=50 err " & Err.Number & " -> " & .Value
        Err.Clear: .Value = 50: L "Value=50 again err " & Err.Number
        Err.Clear: .Value = 500: L "Value=500 err " & Err.Number & " -> " & .Value
        Err.Clear: .Value = -1: L "Value=-1 err " & Err.Number & " -> " & .Value
        .SilentErrors = True
        Err.Clear: .Value = 500: L "Silent Value=500 err " & Err.Number & " -> " & .Value
        .SilentErrors = False
        Err.Clear: .Increment 0: L "Inc 0 err " & Err.Number & " -> " & .Value
        Err.Clear: .Increment 1: L "Inc 1 err " & Err.Number & " -> " & .Value
        Err.Clear: .Increment 2: L "Inc 2 err " & Err.Number & " -> " & .Value
        Err.Clear: .Increment 3: L "Inc 3 err " & Err.Number & " -> " & .Value
        Err.Clear: .Increment 4, 7: L "Inc 4,7 err " & Err.Number & " -> " & .Value
        Err.Clear: .Increment 4, 1000: L "Inc 4,1000 err " & Err.Number & " -> " & .Value
        Err.Clear: .SetValue 20: L "SetValue 20 err " & Err.Number & " -> " & .Value
        Err.Clear: .Max = 10: L "Max=10 err " & Err.Number & " -> Value " & .Value
        Err.Clear: .Min = 30: L "Min=30 err " & Err.Number & " -> Value " & .Value & " Min " & .Min & " Max " & .Max
        Err.Clear: .SmallChange = -1: L "Small=-1 err " & Err.Number
        Err.Clear: .Orientation = 2: L "Orient=2 err " & Err.Number
        Err.Clear: .Appearance = 3: L "App=3 err " & Err.Number
        Err.Clear: L "HitTest(10,10)=" & .HitTest(10, 10) & " err " & Err.Number
        Err.Clear: L "HitTest(-5,-5)=" & .HitTest(-5, -5) & " err " & Err.Number
    End With
    Close #f
    Unload Me
End Sub
