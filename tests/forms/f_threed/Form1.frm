VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form Form1
   Caption         =   "Threed"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   7995
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   7995
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   400
      Left            =   7440
      Top             =   3840
   End
   Begin Threed.SSFrame SSFrame1 
      Height          =   1800
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2400
      _Version        =   65536
      _ExtentX        =   4233
      _ExtentY        =   3175
      _StockProps     =   14
      Caption         =   "SSFrame1"
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Begin Threed.SSOption SSOption1 
         Height          =   400
         Left            =   120
         TabIndex        =   1
         Top             =   300
         Width           =   2000
         _Version        =   65536
         _ExtentX        =   3528
         _ExtentY        =   706
         _StockProps     =   78
         Caption         =   "SSOption1"
         BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   161
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin Threed.SSOption SSOption2 
         Height          =   400
         Left            =   120
         TabIndex        =   2
         Top             =   900
         Width           =   2000
         _Version        =   65536
         _ExtentX        =   3528
         _ExtentY        =   706
         _StockProps     =   78
         Caption         =   "SSOption2"
         BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   161
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
   End
   Begin Threed.SSOption SSOption3 
      Height          =   400
      Left            =   2760
      TabIndex        =   3
      Top             =   120
      Width           =   2000
      _Version        =   65536
      _ExtentX        =   3528
      _ExtentY        =   706
      _StockProps     =   78
      Caption         =   "SSOption3"
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin Threed.SSCheck SSCheck1 
      Height          =   400
      Left            =   2760
      TabIndex        =   4
      Top             =   720
      Width           =   2000
      _Version        =   65536
      _ExtentX        =   3528
      _ExtentY        =   706
      _StockProps     =   78
      Caption         =   "SSCheck1"
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin Threed.SSCommand SSCommand1 
      Height          =   600
      Left            =   2760
      TabIndex        =   5
      Top             =   1320
      Width           =   2000
      _Version        =   65536
      _ExtentX        =   3528
      _ExtentY        =   1058
      _StockProps     =   78
      Caption         =   "SSCommand1"
   End
   Begin Threed.SSPanel SSPanel1 
      Height          =   1200
      Left            =   120
      TabIndex        =   6
      Top             =   2160
      Width           =   4600
      _Version        =   65536
      _ExtentX        =   8114
      _ExtentY        =   2117
      _StockProps     =   15
      Caption         =   "SSPanel1"
      BackColor       =   15790320
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Begin Threed.SSCheck SSCheck2 
         Height          =   400
         Left            =   120
         TabIndex        =   7
         Top             =   120
         Width           =   2000
         _Version        =   65536
         _ExtentX        =   3528
         _ExtentY        =   706
         _StockProps     =   78
         Caption         =   "SSCheck2"
         BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   161
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
   End
   Begin Threed.SSRibbon SSRibbon1 
      Height          =   600
      Left            =   5040
      TabIndex        =   8
      Top             =   120
      Width           =   600
      _Version        =   65536
      _ExtentX        =   1058
      _ExtentY        =   1058
      _StockProps     =   65
      BackColor       =   15790320
   End
   Begin Threed.SSRibbon SSRibbon2 
      Height          =   600
      Left            =   5760
      TabIndex        =   9
      Top             =   120
      Width           =   600
      _Version        =   65536
      _ExtentX        =   1058
      _ExtentY        =   1058
      _StockProps     =   65
      BackColor       =   15790320
   End
   Begin Threed.SSRibbon SSRibbon3 
      Height          =   600
      Left            =   6480
      TabIndex        =   10
      Top             =   120
      Width           =   600
      _Version        =   65536
      _ExtentX        =   1058
      _ExtentY        =   1058
      _StockProps     =   65
      BackColor       =   15790320
      GroupNumber     =   2
      GroupAllowAllUp =   0   'False
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 30 oracle (DEV-30 f_threed): the Sheridan 3D Controls (THREED32.OCX) at run time: their values, errors, the
' events their changes fire, the groups of SSOption (by container) and SSRibbon (GroupNumber), the containers, then
' the keyboard (SendKeys) into them. The form must stay the active window while it runs.
Private gStep As Integer

Private Function E() As String
    If Err.Number Then E = "err " & Err.Number & " " & Err.Description Else E = "ok"
    Err.Clear
End Function

Private Function OV() As String
    OV = "opt " & SSOption1.Value & " " & SSOption2.Value & " " & SSOption3.Value
End Function

Private Function RV() As String
    RV = "rib " & SSRibbon1.Value & " " & SSRibbon2.Value & " " & SSRibbon3.Value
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
        If TypeName(c) <> "Timer" Then L c.Name & " " & TypeName(c) & " in " & c.Container.Name & " hWnd " & (c.hWnd <> 0) & " TabIndex " & c.TabIndex
    Next
    L "== SSCheck"
    L "Value " & SSCheck1.Value & " Caption " & SSCheck1.Caption & " Alignment " & SSCheck1.Alignment & " Font3D " & SSCheck1.Font3D
    SSCheck1.Value = True: L "set True " & E() & " -> " & SSCheck1.Value
    SSCheck1.Value = True: L "set True again " & E() & " -> " & SSCheck1.Value
    SSCheck1.Value = False: L "set False " & E() & " -> " & SSCheck1.Value
    SSCheck1.Value = 5: L "set 5 " & E() & " -> " & SSCheck1.Value
    SSCheck1.Value = 0: L "set 0 " & E() & " -> " & SSCheck1.Value
    SSCheck1.Caption = "Check &one": L "Caption " & E() & " " & SSCheck1.Caption
    L "== SSOption"
    L OV()
    SSOption1.Value = True: L "1 True " & E() & " " & OV()
    SSOption2.Value = True: L "2 True " & E() & " " & OV()
    SSOption3.Value = True: L "3 True " & E() & " " & OV()
    SSOption2.Value = True: L "2 True again " & E() & " " & OV()
    SSOption2.Value = False: L "2 False " & E() & " " & OV()
    SSOption1.Value = True: L "1 True " & E() & " " & OV()
    L "== SSCommand"
    L "Value " & SSCommand1.Value & " BevelWidth " & SSCommand1.BevelWidth & " AutoSize " & SSCommand1.AutoSize
    SSCommand1.Value = True: L "Value True " & E() & " -> " & SSCommand1.Value
    SSCommand1.DoClick: L "DoClick " & E()
    SSCommand1.BevelWidth = 10: L "BevelWidth 10 " & E() & " -> " & SSCommand1.BevelWidth
    SSCommand1.BevelWidth = 11: L "BevelWidth 11 " & E() & " -> " & SSCommand1.BevelWidth
    SSCommand1.BevelWidth = 2
    L "== SSPanel"
    L "BevelWidth " & SSPanel1.BevelWidth & " BorderWidth " & SSPanel1.BorderWidth & " Outer " & SSPanel1.BevelOuter & " Inner " & SSPanel1.BevelInner & " Align " & SSPanel1.Alignment
    SSPanel1.BevelWidth = 30: L "BevelWidth 30 " & E() & " -> " & SSPanel1.BevelWidth
    SSPanel1.BevelWidth = 31: L "BevelWidth 31 " & E() & " -> " & SSPanel1.BevelWidth
    SSPanel1.BorderWidth = 30: L "BorderWidth 30 " & E() & " -> " & SSPanel1.BorderWidth
    SSPanel1.BorderWidth = 31: L "BorderWidth 31 " & E() & " -> " & SSPanel1.BorderWidth
    SSPanel1.BevelWidth = 1: SSPanel1.BorderWidth = 3
    SSPanel1.FloodType = 1: L "FloodType 1 " & E() & " Caption " & SSPanel1.Caption
    SSPanel1.FloodPercent = 50: L "FloodPercent 50 " & E() & " -> " & SSPanel1.FloodPercent & " Caption " & SSPanel1.Caption
    SSPanel1.FloodPercent = 100: L "FloodPercent 100 " & E() & " -> " & SSPanel1.FloodPercent
    SSPanel1.FloodPercent = 101: L "FloodPercent 101 " & E() & " -> " & SSPanel1.FloodPercent
    SSPanel1.FloodType = 0: L "FloodType 0 " & E() & " Percent " & SSPanel1.FloodPercent
    L "== SSRibbon"
    L RV() & " groups " & SSRibbon1.GroupNumber & " " & SSRibbon2.GroupNumber & " " & SSRibbon3.GroupNumber
    SSRibbon1.Value = True: L "1 True " & E() & " " & RV()
    SSRibbon2.Value = True: L "2 True " & E() & " " & RV()
    SSRibbon2.Value = False: L "2 False " & E() & " " & RV()
    SSRibbon3.Value = True: L "3 True " & E() & " " & RV()
    SSRibbon3.Value = False: L "3 False " & E() & " " & RV()
    SSRibbon2.GroupNumber = 2: L "2 group 2 " & E() & " " & RV()
    SSRibbon2.Value = True: L "2 True " & E() & " " & RV()
    SSRibbon2.GroupNumber = 0: L "2 group 0 " & E() & " " & RV()
    SSRibbon1.Value = True: L "1 True " & E() & " " & RV()
    SSRibbon2.Value = True: L "2 True " & E() & " " & RV()
    SSRibbon2.GroupNumber = 99: L "group 99 " & E(): SSRibbon2.GroupNumber = 100: L "group 100 " & E() & " -> " & SSRibbon2.GroupNumber
    SSRibbon1.BevelWidth = 2: L "bevel 2 " & E(): SSRibbon1.BevelWidth = 3: L "bevel 3 " & E() & " -> " & SSRibbon1.BevelWidth
    L "== SSFrame"
    L "Caption " & SSFrame1.Caption & " Align " & SSFrame1.Alignment & " ShadowStyle " & SSFrame1.ShadowStyle
    SSFrame1.Enabled = False: L "frame disabled " & E() & " opt1 enabled " & SSOption1.Enabled
    SSFrame1.Enabled = True
    Set SSCheck2.Container = SSFrame1: L "set container " & E() & " " & SSCheck2.Container.Name
    Set SSCheck2.Container = SSPanel1
End Sub

Private Sub Timer1_Timer()
    On Error Resume Next
    gStep = gStep + 1
    Select Case gStep
    Case 1
        L "== keyboard"
        SSCheck1.Value = False
        SSCheck1.SetFocus: L "SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys " "
    Case 2
        L "space -> " & SSCheck1.Value & " active " & Screen.ActiveControl.Name
        SendKeys "{TAB}"
    Case 3
        L "tab -> " & Screen.ActiveControl.Name
        SendKeys " "
    Case 4
        L "space on " & Screen.ActiveControl.Name
        SSOption3.Value = False
        SSOption3.SetFocus: L "option SetFocus " & E() & " " & Screen.ActiveControl.Name & " " & OV()
        SendKeys " "
    Case 5
        L "space -> " & OV()
        SSOption1.SetFocus: L "option1 SetFocus " & E() & " " & Screen.ActiveControl.Name & " " & OV()
        SendKeys "{DOWN}"
    Case 6
        L "down -> " & Screen.ActiveControl.Name & " " & OV()
        SSCommand1.SetFocus: L "cmd SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys "{ENTER}"
    Case 7
        L "enter on " & Screen.ActiveControl.Name
        SendKeys "{TAB}"
    Case 8
        L "tab -> " & Screen.ActiveControl.Name
        L "== end"
        Timer1.Enabled = False
        Unload Me
    End Select
End Sub

Private Sub Form_Unload(Cancel As Integer)
    LogClose
End Sub

Private Sub SSCheck1_Click(Value As Integer): L "  ev SSCheck1_Click " & Value: End Sub
Private Sub SSCheck2_Click(Value As Integer): L "  ev SSCheck2_Click " & Value: End Sub
Private Sub SSOption1_Click(Value As Integer): L "  ev SSOption1_Click " & Value: End Sub
Private Sub SSOption2_Click(Value As Integer): L "  ev SSOption2_Click " & Value: End Sub
Private Sub SSOption3_Click(Value As Integer): L "  ev SSOption3_Click " & Value: End Sub
Private Sub SSCommand1_Click(): L "  ev SSCommand1_Click": End Sub
Private Sub SSRibbon1_Click(Value As Integer): L "  ev SSRibbon1_Click " & Value: End Sub
Private Sub SSRibbon2_Click(Value As Integer): L "  ev SSRibbon2_Click " & Value: End Sub
Private Sub SSRibbon3_Click(Value As Integer): L "  ev SSRibbon3_Click " & Value: End Sub
Private Sub SSPanel1_Click(): L "  ev SSPanel1_Click": End Sub
Private Sub SSFrame1_Click(): L "  ev SSFrame1_Click": End Sub
Private Sub SSCheck1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev SSCheck1_KeyDown " & KeyCode: End Sub
Private Sub SSCheck1_KeyPress(KeyAscii As Integer): L "  ev SSCheck1_KeyPress " & KeyAscii: End Sub
Private Sub SSCheck1_KeyUp(KeyCode As Integer, Shift As Integer): L "  ev SSCheck1_KeyUp " & KeyCode: End Sub
Private Sub SSCommand1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev SSCommand1_KeyDown " & KeyCode: End Sub
Private Sub SSCommand1_KeyUp(KeyCode As Integer, Shift As Integer): L "  ev SSCommand1_KeyUp " & KeyCode: End Sub
Private Sub SSOption1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev SSOption1_KeyDown " & KeyCode: End Sub
Private Sub SSCheck1_GotFocus(): L "  ev SSCheck1_GotFocus": End Sub
Private Sub SSCheck1_LostFocus(): L "  ev SSCheck1_LostFocus": End Sub
Private Sub SSCommand1_GotFocus(): L "  ev SSCommand1_GotFocus": End Sub
Private Sub SSOption1_GotFocus(): L "  ev SSOption1_GotFocus": End Sub
Private Sub SSOption2_GotFocus(): L "  ev SSOption2_GotFocus": End Sub
