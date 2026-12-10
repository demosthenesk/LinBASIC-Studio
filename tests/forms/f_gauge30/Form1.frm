VERSION 5.00
Object = "{7A080CC8-26E2-101B-AEBD-04021C009402}#1.0#0"; "GAUGE32.OCX"
Object = "{B16553C3-06DB-101B-85B2-0000C009BE81}#1.0#0"; "SPIN32.OCX"
Object = "{B9D22273-0C24-101B-AEBD-04021C009402}#1.0#0"; "KEYSTA32.OCX"
Object = "{F72CC888-5ADC-101B-A56C-00AA003668DC}#1.0#0"; "ANIBTN32.OCX"
Begin VB.Form Form1
   Caption         =   "Gauge"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   6000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   400
      Left            =   5400
      Top             =   2400
   End
   Begin GaugeLib.Gauge Gauge1 
      Height          =   495
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2400
      _Version        =   65536
      _ExtentX        =   4233
      _ExtentY        =   873
      _StockProps     =   73
      NeedleWidth     =   1
   End
   Begin GaugeLib.Gauge Gauge2 
      Height          =   1215
      Left            =   120
      TabIndex        =   1
      Top             =   720
      Width           =   1215
      _Version        =   65536
      _ExtentX        =   2143
      _ExtentY        =   2143
      _StockProps     =   73
      NeedleWidth     =   1
      Style           =   2
      Value           =   30
   End
   Begin Spin.SpinButton SpinButton1 
      Height          =   735
      Left            =   2760
      TabIndex        =   2
      Top             =   120
      Width           =   375
      _Version        =   65536
      _ExtentX        =   661
      _ExtentY        =   1296
      _StockProps     =   73
   End
   Begin KeyStatLib.MhState MhState1 
      Height          =   375
      Left            =   3360
      TabIndex        =   3
      Top             =   120
      Width           =   855
      _Version        =   65536
      _ExtentX        =   1508
      _ExtentY        =   661
      _StockProps     =   65
   End
   Begin AniBtn.AniPushButton AniPushButton1 
      Height          =   495
      Left            =   2760
      TabIndex        =   4
      Top             =   1080
      Width           =   1800
      _Version        =   65536
      _ExtentX        =   3175
      _ExtentY        =   873
      _StockProps     =   111
      Caption         =   "AniPushButton1"
      ButtonVersion   =   1024
   End
   Begin AniBtn.AniPushButton AniPushButton2 
      Height          =   495
      Left            =   2760
      TabIndex        =   5
      Top             =   1680
      Width           =   1800
      _Version        =   65536
      _ExtentX        =   3175
      _ExtentY        =   873
      _StockProps     =   111
      Caption         =   "AniPushButton2"
      ButtonVersion   =   1024
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 30 oracle (DEV-30 f_gauge30): Gauge (GAUGE32.OCX), SpinButton (SPIN32.OCX), MhState (KEYSTA32.OCX) and
' AniPushButton (ANIBTN32.OCX) at run time: their values, errors, the events their changes fire, the keyboard
' (SendKeys). The form must stay the active window while it runs.
Private gStep As Integer

Private Function E() As String
    If Err.Number Then E = "err " & Err.Number & " " & Err.Description Else E = "ok"
    Err.Clear
End Function

Private Function GV() As String
    GV = "min " & Gauge1.Min & " max " & Gauge1.Max & " value " & Gauge1.Value
End Function

Private Sub Form_Load()
    Me.Show
    RunAll
    gStep = 0
    Timer1.Enabled = True
End Sub

Private Sub RunAll()
    Dim c As Control
    On Error Resume Next
    For Each c In Me.Controls
        If TypeName(c) <> "Timer" Then L c.Name & " " & TypeName(c) & " hWnd " & (c.hWnd <> 0) & " TabIndex " & c.TabIndex
    Next
    L "== Gauge"
    L GV() & " style " & Gauge1.Style & " needle " & Gauge1.NeedleWidth & " inner " & Gauge1.InnerTop & Gauge1.InnerLeft & Gauge1.InnerRight & Gauge1.InnerBottom
    L "Gauge2 " & Gauge2.Style & " " & Gauge2.Value
    Gauge1.Value = 50: L "value 50 " & E() & " " & GV()
    Gauge1.Value = 50: L "value 50 again " & E() & " " & GV()
    Gauge1.Max = 40: L "max 40 " & E() & " " & GV()
    Gauge1.Min = 45: L "min 45 " & E() & " " & GV()
    Gauge1.Min = 39: L "min 39 " & E() & " " & GV()
    Gauge1.Min = 40: L "min 40 " & E() & " " & GV()
    Gauge1.Max = 39: L "max 39 " & E() & " " & GV()
    Gauge1.Min = 0: Gauge1.Max = 100: L "reset " & E() & " " & GV()
    Gauge1.Value = 101: L "value 101 " & E() & " " & GV()
    Gauge1.Value = -1: L "value -1 " & E() & " " & GV()
    Gauge1.Value = 0: L "value 0 " & E() & " " & GV()
    Gauge1.Max = 32767: L "max 32767 " & E() & " " & GV()
    Gauge1.InnerTop = 0: L "innertop 0 " & E() & " " & Gauge1.InnerTop
    Gauge1.NeedleWidth = 0: L "needle 0 " & E() & " " & Gauge1.NeedleWidth
    L "== SpinButton"
    L "orient " & SpinButton1.SpinOrientation & " delay " & SpinButton1.Delay & " td " & SpinButton1.TdThickness & " border " & SpinButton1.BorderThickness & " shadow " & SpinButton1.ShadowThickness
    SpinButton1.SpinOrientation = 1: L "orient 1 " & E() & " " & SpinButton1.SpinOrientation
    SpinButton1.Delay = 0: L "delay 0 " & E() & " " & SpinButton1.Delay
    SpinButton1.Delay = -1: L "delay -1 " & E() & " " & SpinButton1.Delay
    SpinButton1.LightColor = -1: L "lightcolor -1 " & E() & " " & SpinButton1.LightColor
    SpinButton1.ShadeColor = &H80000099: L "shadecolor bad " & E() & " " & SpinButton1.ShadeColor
    L "== MhState"
    L "style " & MhState1.Style & " interval " & MhState1.TimerInterval & " autosize " & MhState1.Autosize
    MhState1.Style = 4: L "style 4 " & E() & " " & MhState1.Style
    MhState1.TimerInterval = 0: L "interval 0 " & E() & " " & MhState1.TimerInterval
    MhState1.TimerInterval = 100000: L "interval 100000 " & E() & " " & MhState1.TimerInterval
    L "== AniPushButton"
    L "value " & AniPushButton1.Value & " frame " & AniPushButton1.Frame & " cycle " & AniPushButton1.Cycle & " caption " & AniPushButton1.Caption & " textpos " & AniPushButton1.TextPosition & " speed " & AniPushButton1.Speed & " version " & AniPushButton1.ButtonVersion
    AniPushButton1.Value = 1: L "value 1 " & E() & " " & AniPushButton1.Value
    AniPushButton1.Value = 2: L "value 2 " & E() & " " & AniPushButton1.Value
    AniPushButton1.Caption = "Ani &one": L "caption " & E() & " " & AniPushButton1.Caption
    AniPushButton1.Frame = 1: L "frame 1 " & E()
    AniPushButton1.SpecialOp = 1: L "specialop 1 " & E()
    L "picture " & TypeName(AniPushButton1.Picture) & " " & E()
End Sub

Private Sub Timer1_Timer()
    On Error Resume Next
    gStep = gStep + 1
    Select Case gStep
    Case 1
        L "== keyboard"
        L "active " & Screen.ActiveControl.Name
        Gauge1.SetFocus: L "gauge SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys "{RIGHT}"
    Case 2
        L "right -> " & GV() & " active " & Screen.ActiveControl.Name
        SendKeys "{TAB}"
    Case 3
        L "tab -> " & Screen.ActiveControl.Name
        AniPushButton1.SetFocus: L "ani SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys " "
    Case 4
        L "space -> " & AniPushButton1.Value
        SendKeys "{ENTER}"
    Case 5
        L "enter -> " & AniPushButton1.Value & " active " & Screen.ActiveControl.Name
        SendKeys "{TAB}"
    Case 6
        L "tab -> " & Screen.ActiveControl.Name
        L "== end"
        Timer1.Enabled = False
        Unload Me
    End Select
End Sub

Private Sub Form_Unload(Cancel As Integer)
    LogClose
End Sub

Private Sub Gauge1_Change(): L "  ev Gauge1_Change " & Gauge1.Value: End Sub
Private Sub Gauge1_Click(): L "  ev Gauge1_Click": End Sub
Private Sub Gauge1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev Gauge1_KeyDown " & KeyCode: End Sub
Private Sub Gauge1_GotFocus(): L "  ev Gauge1_GotFocus": End Sub
Private Sub Gauge2_Change(): L "  ev Gauge2_Change " & Gauge2.Value: End Sub
Private Sub SpinButton1_SpinUp(): L "  ev SpinButton1_SpinUp": End Sub
Private Sub SpinButton1_SpinDown(): L "  ev SpinButton1_SpinDown": End Sub
Private Sub MhState1_Change(): L "  ev MhState1_Change": End Sub
Private Sub MhState1_GotFocus(): L "  ev MhState1_GotFocus": End Sub
Private Sub AniPushButton1_Click(): L "  ev AniPushButton1_Click " & AniPushButton1.Value: End Sub
Private Sub AniPushButton1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev AniPushButton1_KeyDown " & KeyCode: End Sub
Private Sub AniPushButton1_KeyUp(KeyCode As Integer, Shift As Integer): L "  ev AniPushButton1_KeyUp " & KeyCode: End Sub
Private Sub AniPushButton1_GotFocus(): L "  ev AniPushButton1_GotFocus": End Sub
Private Sub AniPushButton2_GotFocus(): L "  ev AniPushButton2_GotFocus": End Sub
