VERSION 5.00
Object = "{CFC13920-9EF4-11D0-B72F-0000C04D4C0A}#6.0#0"; "MSWLESS.OCX"
Begin VB.Form Form1 
   Caption         =   "Windowless"
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   7995
   LinkTopic       =   "Form1"
   ScaleHeight     =   6000
   ScaleWidth      =   7995
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   400
      Left            =   7440
      Top             =   5400
   End
   Begin MSWLess.WLList WLList2 
      Height          =   900
      Left            =   5040
      TabIndex        =   13
      Top             =   3000
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1588
      _Version        =   393216
      IntegralHeight  =   0   'False
      Style           =   1
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      Appearance      =   1
      List            =   "Form1.frx":0050
   End
   Begin MSWLess.WLCombo WLCombo2 
      Height          =   315
      Left            =   1800
      TabIndex        =   12
      Top             =   4500
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   556
      _Version        =   393216
      Style           =   2
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      Appearance      =   1
      List            =   "Form1.frx":006C
   End
   Begin MSWLess.WLOption WLOption4 
      Height          =   375
      Left            =   1800
      TabIndex        =   11
      Top             =   3900
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   661
      _Version        =   393216
      Group           =   "G2"
      Caption         =   "Opt 4"
      Appearance      =   1
   End
   Begin MSWLess.WLOption WLOption3 
      Height          =   375
      Left            =   1800
      TabIndex        =   10
      Top             =   3500
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   661
      _Version        =   393216
      Value           =   -1  'True
      Group           =   "G2"
      Caption         =   "Opt 3"
      Appearance      =   1
   End
   Begin MSWLess.WLOption WLOption2 
      Height          =   375
      Left            =   100
      TabIndex        =   9
      Top             =   3900
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   661
      _Version        =   393216
      Caption         =   "Opt 2"
      Appearance      =   1
   End
   Begin MSWLess.WLVScroll WLVScroll1 
      Height          =   1500
      Left            =   7000
      TabIndex        =   8
      Top             =   100
      Width           =   255
      _ExtentX        =   450
      _ExtentY        =   2646
      _Version        =   393216
      LargeChange     =   5
      SmallChange     =   2
      Min             =   5
      Max             =   50
      Value           =   10
   End
   Begin MSWLess.WLHScroll WLHScroll1 
      Height          =   255
      Left            =   100
      TabIndex        =   7
      Top             =   5500
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   450
      _Version        =   393216
      LargeChange     =   30
      SmallChange     =   3
      Min             =   -10
      Max             =   100
      Value           =   20
   End
   Begin MSWLess.WLList WLList1 
      Height          =   1200
      Left            =   3400
      TabIndex        =   6
      Top             =   3000
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   2117
      _Version        =   393216
      Sorted          =   -1  'True
      ListCount       =   3
      IntegralHeight  =   0   'False
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      Appearance      =   1
      List            =   "Form1.frx":0000
   End
   Begin MSWLess.WLCombo WLCombo1 
      Height          =   315
      Left            =   100
      TabIndex        =   5
      Top             =   4500
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   556
      _Version        =   393216
      Text            =   "WLCombo1"
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      Appearance      =   1
      List            =   "Form1.frx":0088
   End
   Begin MSWLess.WLOption WLOption1 
      Height          =   375
      Left            =   100
      TabIndex        =   4
      Top             =   3500
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   661
      _Version        =   393216
      Caption         =   "Opt 1"
      Appearance      =   1
   End
   Begin MSWLess.WLCheck WLCheck1 
      Height          =   375
      Left            =   100
      TabIndex        =   3
      Top             =   3000
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   661
      _Version        =   393216
      Caption         =   "Check 1"
      Appearance      =   1
   End
   Begin MSWLess.WLCommand WLCommand1 
      Height          =   495
      Left            =   100
      TabIndex        =   2
      Top             =   2300
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   873
      _Version        =   393216
      Caption         =   "Cmd &1"
      Appearance      =   1
   End
   Begin MSWLess.WLFrame WLFrame1 
      Height          =   1500
      Left            =   3400
      TabIndex        =   1
      Top             =   200
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   2646
      _Version        =   393216
      Caption         =   "Frame 1"
      BorderStyle     =   1
      Appearance      =   1
   End
   Begin MSWLess.WLText WLText1 
      Height          =   375
      Left            =   100
      TabIndex        =   0
      Top             =   200
      Width           =   3000
      _ExtentX        =   5292
      _ExtentY        =   661
      _Version        =   393216
      Text            =   "WLText1"
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      BorderStyle     =   1
      Appearance      =   1
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 29 oracle w1: Microsoft Windowless Controls 6.0 (MSWLESS.OCX) at run time: the values the form gives them,
' their properties and errors, the events their changes fire, Group of WLOption, a WLFrame that is no container,
' no hWnd; then the keyboard (SendKeys) into them. The form must stay the active window while it runs.
Private gStep As Integer

Private Function E() As String
    If Err.Number Then E = "err " & Err.Number & " " & Err.Description Else E = "ok"
    Err.Clear
End Function

Private Sub Form_Load()
    Me.Show
    RunAll
    gStep = 0
    Timer1.Enabled = True
End Sub

Private Sub RunAll()
    Dim c As Control, o As Object, v As Variant, i As Integer, s As String
    On Error Resume Next
    L "== controls (" & Me.Controls.Count & ")"
    For Each c In Me.Controls
        s = c.Name & " " & TypeName(c)
        v = Empty: v = c.hWnd: s = s & " hWnd " & E()
        s = s & " TabIndex " & c.TabIndex: E
        s = s & " Container " & c.Container.Name: E
        L s
    Next
    L "== WLText1"
    L "Text " & WLText1.Text & "|" & WLText1 & "| Alignment " & WLText1.Alignment & " BorderStyle " & WLText1.BorderStyle
    L "ForeColor " & WLText1.ForeColor & " BackColor " & WLText1.BackColor & " Appearance " & WLText1.Appearance
    L "HideSelection " & WLText1.HideSelection & " Locked " & WLText1.Locked & " MaxLength " & WLText1.MaxLength & " MultiLine " & WLText1.MultiLine
    L "PasswordChar [" & WLText1.PasswordChar & "] ScrollBars " & WLText1.ScrollBars & " SelStart " & WLText1.SelStart & " SelLength " & WLText1.SelLength
    L "Font " & WLText1.FontName & " " & WLText1.FontSize & " " & WLText1.FontBold & " " & WLText1.Font.Charset & " MousePointer " & WLText1.MousePointer & " RightToLeft " & WLText1.RightToLeft
    L "OLEDragMode " & WLText1.OLEDragMode & " OLEDropMode " & WLText1.OLEDropMode & " Enabled " & WLText1.Enabled & " Visible " & WLText1.Visible & " TabStop " & WLText1.TabStop
    WLText1.Text = "hello world": L "Text= " & E() & " " & WLText1.Text
    WLText1.SelStart = 1: WLText1.SelLength = 3: L "Sel " & E() & " [" & WLText1.SelText & "] " & WLText1.SelStart & " " & WLText1.SelLength
    WLText1.SelText = "XY": L "SelText= " & E() & " " & WLText1.Text & " " & WLText1.SelStart & " " & WLText1.SelLength
    WLText1.SelStart = 100: L "SelStart=100 " & E() & " " & WLText1.SelStart
    WLText1.SelStart = -1: L "SelStart=-1 " & E() & " " & WLText1.SelStart
    WLText1.SelLength = -1: L "SelLength=-1 " & E()
    WLText1.MaxLength = 4: L "MaxLength=4 " & E()
    WLText1.Text = "abcdefg": L "Text=7 " & E() & " " & WLText1.Text
    WLText1.MaxLength = -1: L "MaxLength=-1 " & E() & " " & WLText1.MaxLength
    WLText1.MaxLength = 0
    WLText1.PasswordChar = "ab": L "PasswordChar=ab " & E() & " [" & WLText1.PasswordChar & "]"
    WLText1.PasswordChar = "*": L "PasswordChar=* " & E() & " [" & WLText1.PasswordChar & "]"
    WLText1.PasswordChar = ""
    WLText1.Alignment = 5: L "Alignment=5 " & E() & " " & WLText1.Alignment
    WLText1.Alignment = 2: L "Alignment=2 " & E() & " " & WLText1.Alignment
    WLText1.MultiLine = True: L "MultiLine= " & E() & " " & WLText1.MultiLine
    WLText1.ScrollBars = 2: L "ScrollBars= " & E() & " " & WLText1.ScrollBars
    WLText1.BorderStyle = 0: L "BorderStyle=0 " & E() & " " & WLText1.BorderStyle
    WLText1.Appearance = 0: L "Appearance=0 " & E() & " " & WLText1.Appearance
    WLText1.Locked = True: L "Locked= " & E() & " " & WLText1.Locked
    WLText1.Locked = False
    WLText1.FontBold = True: WLText1.FontName = "Arial": WLText1.Font.Size = 12
    L "Font= " & E() & " " & WLText1.FontName & " " & WLText1.FontSize & " " & WLText1.FontBold
    WLText1.MousePointer = 99: L "MousePointer=99 " & E() & " " & WLText1.MousePointer
    WLText1.MousePointer = 3: L "MousePointer=3 " & E() & " " & WLText1.MousePointer
    WLText1.Text = "": L "Text=empty " & E()
    L "== WLCommand1"
    L "Caption " & WLCommand1.Caption & " Value " & WLCommand1.Value & " Style " & WLCommand1.Style & " Appearance " & WLCommand1.Appearance
    L "BackColor " & WLCommand1.BackColor & " MaskColor " & WLCommand1.MaskColor & " UseMaskColor " & WLCommand1.UseMaskColor & " Picture " & TypeName(WLCommand1.Picture) & " " & (WLCommand1.Picture Is Nothing)
    L "Default " & WLCommand1.Default & " Cancel " & WLCommand1.Cancel & " Enabled " & WLCommand1.Enabled
    Set o = WLCommand1: v = Empty: v = o: L "default " & E() & " " & v
    WLCommand1.Value = True: L "Value=True " & E() & " " & WLCommand1.Value
    WLCommand1.Value = False: L "Value=False " & E() & " " & WLCommand1.Value
    o.DoClick: L "DoClick " & E()
    WLCommand1.Style = 1: L "Style=1 " & E() & " " & WLCommand1.Style
    WLCommand1.Caption = "Go": L "Caption= " & E() & " " & WLCommand1.Caption
    WLCommand1.Enabled = False: WLCommand1.Value = True: L "Value=True disabled " & E() & " " & WLCommand1.Value
    WLCommand1.Enabled = True
    L "== WLCheck1"
    L "Caption " & WLCheck1.Caption & " Value " & WLCheck1.Value & " Alignment " & WLCheck1.Alignment & " Style " & WLCheck1.Style & " ForeColor " & WLCheck1.ForeColor & " BackColor " & WLCheck1.BackColor
    Set o = WLCheck1: v = Empty: v = o: L "default " & E() & " " & v
    WLCheck1.Value = 1: L "Value=1 " & E() & " " & WLCheck1.Value
    WLCheck1.Value = 1: L "Value=1 again " & E() & " " & WLCheck1.Value
    WLCheck1.Value = 3: L "Value=3 " & E() & " " & WLCheck1.Value
    WLCheck1.Value = 2: L "Value=2 " & E() & " " & WLCheck1.Value
    WLCheck1.Value = 0: L "Value=0 " & E() & " " & WLCheck1.Value
    WLCheck1.Alignment = 3: L "Alignment=3 " & E() & " " & WLCheck1.Alignment
    WLCheck1.Style = 1: L "Style=1 " & E() & " " & WLCheck1.Style
    L "== WLOption"
    L "Opt1 " & WLOption1.Value & " [" & WLOption1.Group & "] Opt2 " & WLOption2.Value & " [" & WLOption2.Group & "] Opt3 " & WLOption3.Value & " [" & WLOption3.Group & "] Opt4 " & WLOption4.Value & " [" & WLOption4.Group & "]"
    L "Alignment " & WLOption1.Alignment & " Style " & WLOption1.Style & " ForeColor " & WLOption1.ForeColor
    Set o = WLOption1: v = Empty: v = o: L "default " & E() & " " & v
    WLOption1.Value = True: L "Opt1=True " & E() & " " & WLOption1.Value & WLOption2.Value & WLOption3.Value & WLOption4.Value
    WLOption2.Value = True: L "Opt2=True " & E() & " " & WLOption1.Value & WLOption2.Value & WLOption3.Value & WLOption4.Value
    WLOption4.Value = True: L "Opt4=True " & E() & " " & WLOption1.Value & WLOption2.Value & WLOption3.Value & WLOption4.Value
    WLOption2.Value = True: L "Opt2=True again " & E() & " " & WLOption1.Value & WLOption2.Value & WLOption3.Value & WLOption4.Value
    WLOption2.Value = False: L "Opt2=False " & E() & " " & WLOption1.Value & WLOption2.Value & WLOption3.Value & WLOption4.Value
    WLOption1.Group = "G2": L "Opt1.Group=G2 " & E() & " " & WLOption1.Value & WLOption2.Value & WLOption3.Value & WLOption4.Value
    WLOption1.Value = True: L "Opt1=True " & E() & " " & WLOption1.Value & WLOption2.Value & WLOption3.Value & WLOption4.Value
    Set WLOption2.Container = WLFrame1: L "Container=WLFrame1 " & E() & " " & WLOption2.Container.Name
    L "== WLFrame1"
    L "Caption " & WLFrame1.Caption & " BorderStyle " & WLFrame1.BorderStyle & " ClipControls " & WLFrame1.ClipControls & " ForeColor " & WLFrame1.ForeColor & " BackColor " & WLFrame1.BackColor
    Set o = WLFrame1: v = Empty: v = o: L "default " & E() & " " & v
    WLFrame1.BorderStyle = 2: L "BorderStyle=2 " & E() & " " & WLFrame1.BorderStyle
    WLFrame1.BorderStyle = 0: L "BorderStyle=0 " & E() & " " & WLFrame1.BorderStyle
    WLFrame1.ClipControls = False: L "ClipControls= " & E() & " " & WLFrame1.ClipControls
    WLFrame1.Caption = "F": L "Caption= " & E() & " " & WLFrame1.Caption
    L "== WLCombo1"
    L "Text " & WLCombo1.Text & " Style " & WLCombo1.Style & " ListCount " & WLCombo1.ListCount & " ListIndex " & WLCombo1.ListIndex & " Sorted " & WLCombo1.Sorted & " IntegralHeight " & WLCombo1.IntegralHeight & " Locked " & WLCombo1.Locked
    L "NewIndex " & WLCombo1.NewIndex & " TopIndex " & WLCombo1.TopIndex & " SelStart " & WLCombo1.SelStart & " SelLength " & WLCombo1.SelLength
    Set o = WLCombo1: v = Empty: v = o: L "default " & E() & " " & v
    WLCombo1.AddItem "b": WLCombo1.AddItem "a": WLCombo1.AddItem "c", 0: L "AddItem " & E() & " " & WLCombo1.ListCount & " NewIndex " & WLCombo1.NewIndex
    For i = 0 To WLCombo1.ListCount - 1: s = s & WLCombo1.List(i) & ",": Next: L "List " & s
    L "List(9) [" & WLCombo1.List(9) & "] " & E() & " List(-1) [" & WLCombo1.List(-1) & "] " & E()
    WLCombo1.AddItem "x", 9: L "AddItem ,9 " & E()
    WLCombo1.ListIndex = 1: L "ListIndex=1 " & E() & " " & WLCombo1.ListIndex & " " & WLCombo1.Text
    WLCombo1.ListIndex = 5: L "ListIndex=5 " & E() & " " & WLCombo1.ListIndex
    WLCombo1.ListIndex = -1: L "ListIndex=-1 " & E() & " " & WLCombo1.ListIndex & " [" & WLCombo1.Text & "]"
    WLCombo1.Text = "zz": L "Text=zz " & E() & " " & WLCombo1.Text & " " & WLCombo1.ListIndex
    WLCombo1.Text = "a": L "Text=a " & E() & " " & WLCombo1.Text & " " & WLCombo1.ListIndex
    WLCombo1.ItemData(1) = 42: L "ItemData " & E() & " " & WLCombo1.ItemData(1) & " " & WLCombo1.ItemData(0)
    WLCombo1.List(1) = "B2": L "List(1)= " & E() & " " & WLCombo1.List(1)
    WLCombo1.RemoveItem 0: L "RemoveItem 0 " & E() & " " & WLCombo1.ListCount & " " & WLCombo1.List(0)
    WLCombo1.RemoveItem 9: L "RemoveItem 9 " & E()
    WLCombo1.Sorted = True: L "Sorted= " & E() & " " & WLCombo1.Sorted
    WLCombo1.Style = 1: L "Style= " & E() & " " & WLCombo1.Style
    WLCombo1.Clear: L "Clear " & E() & " " & WLCombo1.ListCount & " " & WLCombo1.ListIndex & " [" & WLCombo1.Text & "]"
    L "== WLCombo2"
    L "Text [" & WLCombo2.Text & "] ListCount " & WLCombo2.ListCount & " ListIndex " & WLCombo2.ListIndex & " Style " & WLCombo2.Style
    WLCombo2.AddItem "one": WLCombo2.AddItem "two"
    WLCombo2.Text = "two": L "Text=two " & E() & " " & WLCombo2.ListIndex & " " & WLCombo2.Text
    WLCombo2.Text = "nope": L "Text=nope " & E() & " " & WLCombo2.ListIndex & " " & WLCombo2.Text
    WLCombo2.SelText = "x": L "SelText " & E()
    L "== WLList1"
    s = "": For i = 0 To WLList1.ListCount - 1: s = s & WLList1.List(i) & "=" & WLList1.ItemData(i) & ",": Next
    L "ListCount " & WLList1.ListCount & " " & s & " ListIndex " & WLList1.ListIndex & " Sorted " & WLList1.Sorted & " Columns " & WLList1.Columns & " MultiSelect " & WLList1.MultiSelect & " Style " & WLList1.Style
    L "SelCount " & WLList1.SelCount & " TopIndex " & WLList1.TopIndex & " IntegralHeight " & WLList1.IntegralHeight & " Text [" & WLList1.Text & "]"
    Set o = WLList1: v = Empty: v = o: L "default " & E() & " [" & v & "]"
    WLList1.AddItem "delta": L "AddItem delta " & E() & " NewIndex " & WLList1.NewIndex
    WLList1.AddItem "aa": L "AddItem aa " & E() & " NewIndex " & WLList1.NewIndex
    WLList1.ListIndex = 2: L "ListIndex=2 " & E() & " " & WLList1.ListIndex & " " & WLList1.Text & " Selected(2) " & WLList1.Selected(2) & " SelCount " & WLList1.SelCount
    WLList1.Selected(3) = True: L "Selected(3)= " & E() & " " & WLList1.ListIndex & " " & WLList1.Selected(2)
    WLList1.Selected(3) = False: L "Selected(3)=False " & E() & " " & WLList1.ListIndex
    WLList1.Selected(9) = True: L "Selected(9) " & E()
    WLList1.ListIndex = 7: L "ListIndex=7 " & E()
    WLList1.Text = "beta": L "Text=beta " & E() & " " & WLList1.ListIndex
    WLList1.TopIndex = 2: L "TopIndex=2 " & E() & " " & WLList1.TopIndex
    WLList1.MultiSelect = 1: L "MultiSelect= " & E() & " " & WLList1.MultiSelect
    WLList1.Columns = 2: L "Columns= " & E() & " " & WLList1.Columns
    WLList1.Sorted = False: L "Sorted= " & E()
    WLList1.RemoveItem 0: L "RemoveItem 0 " & E() & " " & WLList1.ListCount & " " & WLList1.List(0) & " " & WLList1.ListIndex
    L "== WLList2"
    L "ListCount " & WLList2.ListCount & " Style " & WLList2.Style & " MultiSelect " & WLList2.MultiSelect
    WLList2.AddItem "p": WLList2.AddItem "q": WLList2.AddItem "r"
    WLList2.Selected(1) = True: L "Selected(1)= " & E() & " " & WLList2.SelCount & " " & WLList2.ListIndex
    WLList2.Selected(2) = True: L "Selected(2)= " & E() & " " & WLList2.SelCount & " " & WLList2.ListIndex & " " & WLList2.Selected(1)
    WLList2.ListIndex = 0: L "ListIndex=0 " & E() & " " & WLList2.SelCount & " " & WLList2.Selected(0)
    L "== scroll"
    L "H " & WLHScroll1.Min & " " & WLHScroll1.Max & " " & WLHScroll1.Value & " " & WLHScroll1.SmallChange & " " & WLHScroll1.LargeChange & " V " & WLVScroll1.Min & " " & WLVScroll1.Max & " " & WLVScroll1.Value & " " & WLVScroll1.SmallChange & " " & WLVScroll1.LargeChange
    Set o = WLHScroll1: v = Empty: v = o: L "default " & E() & " " & v
    WLHScroll1.Value = 50: L "Value=50 " & E() & " " & WLHScroll1.Value
    WLHScroll1.Value = 50: L "Value=50 again " & E()
    WLHScroll1.Value = 200: L "Value=200 " & E() & " " & WLHScroll1.Value
    WLHScroll1.Value = -20: L "Value=-20 " & E() & " " & WLHScroll1.Value
    WLHScroll1.Min = 60: L "Min=60 " & E() & " " & WLHScroll1.Value
    WLHScroll1.Max = 0: L "Max=0 " & E() & " " & WLHScroll1.Value & " " & WLHScroll1.Min & " " & WLHScroll1.Max
    WLHScroll1.Value = 30: L "Value=30 " & E() & " " & WLHScroll1.Value
    WLHScroll1.LargeChange = 0: L "LargeChange=0 " & E() & " " & WLHScroll1.LargeChange
    WLHScroll1.SmallChange = -1: L "SmallChange=-1 " & E() & " " & WLHScroll1.SmallChange
    WLHScroll1.Max = 40000: L "Max=40000 " & E()
    WLVScroll1.Value = 45: L "V Value=45 " & E() & " " & WLVScroll1.Value
    WLVScroll1.Enabled = False: L "V Enabled= " & E() & " " & WLVScroll1.Enabled
    L "== visible"
    WLText1.Visible = False: L "Visible=False " & E() & " " & WLText1.Visible
    WLText1.Visible = True
    WLText1.Move 200, 300, 2500, 400: L "Move " & E() & " " & WLText1.Left & " " & WLText1.Top & " " & WLText1.Width & " " & WLText1.Height
    WLText1.ZOrder 0: L "ZOrder " & E()
    WLText1.Refresh: L "Refresh " & E()
    s = "": s = TypeName(WLText1.Object): L "Object " & E() & " " & s
End Sub

Private Sub Timer1_Timer()
    Dim s As String
    On Error Resume Next
    gStep = gStep + 1
    Select Case gStep
    Case 1
        L "== keyboard"
        WLText1.Text = "": WLText1.SetFocus: L "SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys "ab"
    Case 2
        L "typed [" & WLText1.Text & "] " & WLText1.SelStart & " active " & Screen.ActiveControl.Name
        SendKeys "{TAB}"
    Case 3
        L "tab -> " & Screen.ActiveControl.Name
        SendKeys "{TAB}"
    Case 4
        L "tab -> " & Screen.ActiveControl.Name
        WLCheck1.SetFocus: L "check SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys " "
    Case 5
        L "space -> Value " & WLCheck1.Value
        WLCombo1.AddItem "k1": WLCombo1.AddItem "k2": WLCombo1.SetFocus: L "combo SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys "{DOWN}"
    Case 6
        L "down -> " & WLCombo1.ListIndex & " [" & WLCombo1.Text & "]"
        WLHScroll1.SetFocus: L "hscroll SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys "{RIGHT}"
    Case 7
        L "right -> " & WLHScroll1.Value
        WLCommand1.SetFocus: L "cmd SetFocus " & E() & " " & Screen.ActiveControl.Name
        SendKeys " "
    Case 8
        L "== end"
        Timer1.Enabled = False
        Unload Me
    End Select
End Sub

Private Sub Form_Unload(Cancel As Integer)
    LogClose
End Sub

Private Sub WLText1_Change(): L "  ev WLText1_Change": End Sub
Private Sub WLText1_Click(): L "  ev WLText1_Click": End Sub
Private Sub WLText1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev WLText1_KeyDown " & KeyCode & " " & Shift: End Sub
Private Sub WLText1_KeyPress(KeyAscii As Integer): L "  ev WLText1_KeyPress " & KeyAscii: End Sub
Private Sub WLText1_KeyUp(KeyCode As Integer, Shift As Integer): L "  ev WLText1_KeyUp " & KeyCode & " " & Shift: End Sub
Private Sub WLText1_GotFocus(): L "  ev WLText1_GotFocus": End Sub
Private Sub WLText1_LostFocus(): L "  ev WLText1_LostFocus": End Sub
Private Sub WLText1_Validate(Cancel As Boolean): L "  ev WLText1_Validate": End Sub
Private Sub WLCommand1_Click(): L "  ev WLCommand1_Click": End Sub
Private Sub WLCommand1_GotFocus(): L "  ev WLCommand1_GotFocus": End Sub
Private Sub WLCommand1_LostFocus(): L "  ev WLCommand1_LostFocus": End Sub
Private Sub WLCommand1_KeyPress(KeyAscii As Integer): L "  ev WLCommand1_KeyPress " & KeyAscii: End Sub
Private Sub WLCheck1_Click(): L "  ev WLCheck1_Click " & WLCheck1.Value: End Sub
Private Sub WLCheck1_GotFocus(): L "  ev WLCheck1_GotFocus": End Sub
Private Sub WLCheck1_LostFocus(): L "  ev WLCheck1_LostFocus": End Sub
Private Sub WLCheck1_KeyPress(KeyAscii As Integer): L "  ev WLCheck1_KeyPress " & KeyAscii: End Sub
Private Sub WLOption1_Click(): L "  ev WLOption1_Click": End Sub
Private Sub WLOption2_Click(): L "  ev WLOption2_Click": End Sub
Private Sub WLOption3_Click(): L "  ev WLOption3_Click": End Sub
Private Sub WLOption4_Click(): L "  ev WLOption4_Click": End Sub
Private Sub WLOption1_GotFocus(): L "  ev WLOption1_GotFocus": End Sub
Private Sub WLFrame1_Click(): L "  ev WLFrame1_Click": End Sub
Private Sub WLCombo1_Change(): L "  ev WLCombo1_Change": End Sub
Private Sub WLCombo1_Click(): L "  ev WLCombo1_Click " & WLCombo1.ListIndex: End Sub
Private Sub WLCombo1_GotFocus(): L "  ev WLCombo1_GotFocus": End Sub
Private Sub WLCombo1_LostFocus(): L "  ev WLCombo1_LostFocus": End Sub
Private Sub WLCombo1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev WLCombo1_KeyDown " & KeyCode: End Sub
Private Sub WLCombo2_Change(): L "  ev WLCombo2_Change": End Sub
Private Sub WLCombo2_Click(): L "  ev WLCombo2_Click " & WLCombo2.ListIndex: End Sub
Private Sub WLList1_Click(): L "  ev WLList1_Click " & WLList1.ListIndex: End Sub
Private Sub WLList1_Scroll(): L "  ev WLList1_Scroll": End Sub
Private Sub WLList2_Click(): L "  ev WLList2_Click " & WLList2.ListIndex: End Sub
Private Sub WLList2_ItemCheck(ByVal Item As Integer): L "  ev WLList2_ItemCheck " & Item: End Sub
Private Sub WLHScroll1_Change(): L "  ev WLHScroll1_Change " & WLHScroll1.Value: End Sub
Private Sub WLHScroll1_Scroll(): L "  ev WLHScroll1_Scroll " & WLHScroll1.Value: End Sub
Private Sub WLHScroll1_GotFocus(): L "  ev WLHScroll1_GotFocus": End Sub
Private Sub WLHScroll1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev WLHScroll1_KeyDown " & KeyCode: End Sub
Private Sub WLVScroll1_Change(): L "  ev WLVScroll1_Change " & WLVScroll1.Value: End Sub
