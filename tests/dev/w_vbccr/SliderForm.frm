VERSION 5.00
Begin VB.Form SliderForm
   Caption         =   "Slider test"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   405
   ClientWidth     =   4800
   ScaleHeight     =   2400
   ScaleWidth      =   4800
   Begin VB.Timer Robot
      Interval        =   200
      Left            =   3720
      Top             =   1800
   End
   Begin w_vbccr.Slider Slider1
      Height          =   600
      Left            =   120
      TabIndex        =   0
      Top             =   240
      Width           =   4455
      _ExtentX        =   7858
      _ExtentY        =   1058
      Value           =   5
      SelStart        =   5
   End
   Begin VB.Label Label1
      Caption         =   "Label1"
      Height          =   375
      Left            =   120
      TabIndex        =   1
      Top             =   1080
      Width           =   4455
   End
End
Attribute VB_Name = "SliderForm"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' w_vbccr - Krool's VBCCR Slider (github.com/Kr00l/VBCCR, MIT: its Standard EXE version in Builds\ and Common\) in
' a program of VB6 (GitHub issue #5): the control makes a window of comctl32's msctls_trackbar32 with CreateWindowEx
' and subclasses it and its UserControl. Its properties, the keys and the mouse sent to the trackbar (SendMessage
' WM_KEYDOWN / WM_LBUTTONDOWN ...), its events (KeyDown, MouseDown, Scroll, Change, Click) in the order of
' Windows, the geometry of the trackbar (TBM_GETTHUMBRECT / GETCHANNELRECT / GETTICPOS) and its styles.
' VB6 oracle: VB-TESTS/DEV-21/vbccr3. LinBASIC Studio: runtime/forms/trackbar.inc on Linux.
Option Explicit
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, lParam As Any) As Long
Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private F As Integer
Private N As Long

Private Sub Log(ByVal S As String)
    Print #F, S
End Sub

Private Sub Mouse(ByVal Msg As Long, ByVal Btn As Long, ByVal X As Long, ByVal Y As Long)
    SendMessage Slider1.hWnd, Msg, Btn, ByVal (Y * &H10000 + X)
End Sub

Private Sub Key(ByVal Vk As Long)
    SendMessage Slider1.hWnd, &H100, Vk, ByVal 1&
    SendMessage Slider1.hWnd, &H101, Vk, ByVal &HC0000001
End Sub

Private Sub Rects(ByVal What As String)
    Dim R As RECT, C As RECT
    SendMessage Slider1.hWnd, &H419, 0, R
    SendMessage Slider1.hWnd, &H41A, 0, C
    Log What & ": thumb " & R.Left & " " & R.Top & " " & R.Right & " " & R.Bottom & " channel " & C.Left & " " & C.Top & " " & C.Right & " " & C.Bottom
End Sub

Private Sub Form_Load()
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    F = FreeFile
    Open App.Path & "\expected\w_vbccr.txt" For Output As #F
    Log "load: value " & Slider1.Value & " min " & Slider1.Min & " max " & Slider1.Max & " tick " & Slider1.TickFrequency & " small " & Slider1.SmallChange & " large " & Slider1.LargeChange & " orient " & Slider1.Orientation
    Slider1.Max = 20
    Slider1.Value = 7
    Log "set: value " & Slider1.Value & " max " & Slider1.Max
    Slider1.Value = 25
    Log "over max: value " & Slider1.Value
    Label1.Caption = "Value " & Slider1.Value
    Log "ticks " & Slider1.GetNumTicks
End Sub

Private Sub Slider1_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Log "MouseDown " & Button & " value " & Slider1.Value
End Sub

Private Sub Slider1_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Log "MouseUp " & Button & " value " & Slider1.Value
End Sub

Private Sub Slider1_Click()
    Log "Click " & Slider1.Value
End Sub

Private Sub Slider1_KeyDown(KeyCode As Integer, Shift As Integer)
    Log "KeyDown " & KeyCode & " value " & Slider1.Value
End Sub

Private Sub Slider1_KeyUp(KeyCode As Integer, Shift As Integer)
    Log "KeyUp " & KeyCode & " value " & Slider1.Value
End Sub

Private Sub Slider1_Change()
    Log "Change " & Slider1.Value
    Label1.Caption = "Value " & Slider1.Value
End Sub

Private Sub Slider1_Scroll()
    Log "Scroll " & Slider1.Value
End Sub

Private Sub Robot_Timer()
    Dim R As RECT, X As Long, Y As Long, I As Long
    N = N + 1
    Select Case N
    Case 2
        Log "-- keys"
        Key 37: Key 37: Key 36: Key 35: Key 33: Key 34: Key 39: Key 38: Key 40
    Case 4
        Rects "before page"
        SendMessage Slider1.hWnd, &H419, 0, R
        Log "-- page click"
        Mouse &H201, 1, R.Left - 20, (R.Top + R.Bottom) \ 2
        Mouse &H202, 0, R.Left - 20, (R.Top + R.Bottom) \ 2
        Log "after page: value " & Slider1.Value
    Case 6
        Rects "before drag"
        SendMessage Slider1.hWnd, &H419, 0, R
        Log "-- drag"
        X = (R.Left + R.Right) \ 2: Y = (R.Top + R.Bottom) \ 2
        Mouse &H201, 1, X, Y
        Mouse &H200, 1, X - 40, Y
        Mouse &H200, 1, X - 80, Y
        Mouse &H202, 0, X - 80, Y
        Log "after drag: value " & Slider1.Value
    Case 8
        Log "-- code"
        Slider1.SmallChange = 2
        Slider1.LargeChange = 4
        Log "small " & Slider1.SmallChange & " large " & Slider1.LargeChange
        Slider1.Min = 5
        Log "min 5: value " & Slider1.Value & " ticks " & Slider1.GetNumTicks
        Slider1.TickFrequency = 5
        Log "freq 5: ticks " & Slider1.GetNumTicks & " pos1 " & Slider1.GetTickPosition(1)
        For I = 0 To 3
            Log "tic " & I & ": " & SendMessage(Slider1.hWnd, &H403, I, ByVal 0&) & " at " & SendMessage(Slider1.hWnd, &H40F, I, ByVal 0&)
        Next I
        Rects "freq 5"
    Case 10
        Log "-- styles"
        Slider1.TickStyle = SldTickStyleTopLeft
        Rects "top"
        Slider1.TickStyle = SldTickStyleBoth
        Rects "both"
        Slider1.TickStyle = SldTickStyleNone
        Rects "none"
        Log "none: ticks " & Slider1.GetNumTicks
        Slider1.TickStyle = SldTickStyleBottomRight
        Slider1.SelectRange = True
        Slider1.SelStart = 8
        Slider1.SelLength = 6
        Log "sel: start " & Slider1.SelStart & " length " & Slider1.SelLength & " msg " & SendMessage(Slider1.hWnd, &H411, 0, ByVal 0&) & " " & SendMessage(Slider1.hWnd, &H412, 0, ByVal 0&)
        Rects "selrange"
        Slider1.SelectRange = False
        Slider1.Orientation = SldOrientationVertical
        Rects "vertical"
        Key 38: Key 40
        Log "vertical: value " & Slider1.Value
    Case 12
        Robot.Enabled = False
        Log "end: value " & Slider1.Value
        Close #F
        Unload Me
    End Select
End Sub
