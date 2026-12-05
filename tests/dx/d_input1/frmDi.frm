VERSION 5.00
Begin VB.Form frmDi
   Caption         =   "Di"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   StartUpPosition =   0  'Manual
   Begin VB.Timer Timer1
      Interval        =   20
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "frmDi"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Implements DirectXEvent
Dim dx As New DirectX7, di As DirectInput, kb As DirectInputDevice, ms As DirectInputDevice, kb2 As DirectInputDevice
Dim f As Integer, ev As Long, fired As Long, ticks As Long, seen As String, down As String, bufd As String

Private Sub DirectXEvent_DXCallback(ByVal eventid As Long)
    fired = fired + 1
End Sub

Sub L(s As String)
    Print #f, s
End Sub

Function E() As String
    E = Err.Number & " (" & Hex(Err.Number) & ") " & Replace(Err.Description, vbLf, "|")
    Err.Clear
End Function

Private Sub Form_Load()
    Dim en As DirectInputEnumDevices, i As Long, it As DirectInputDeviceInstance, c As DIDEVCAPS
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Me.Move 0, 0
    Me.Show
    On Error Resume Next
    Set di = dx.DirectInputCreate
    L "create " & E()
    Set en = di.GetDIEnumDevices(0, DIEDFL_ATTACHEDONLY)
    L "enum all " & en.GetCount & " " & E()
    For i = 1 To en.GetCount
        Set it = en.GetItem(i)
        L "  " & i & " " & it.GetProductName & "|" & it.GetInstanceName & "|" & it.GetGuidInstance & "|" & it.GetGuidProduct & "|" & Hex(it.GetDevType) & " " & E()
    Next
    Set en = di.GetDIEnumDevices(DIDEVTYPE_KEYBOARD, 0)
    L "enum kb " & en.GetCount & " " & E()
    Set en = di.GetDIEnumDevices(DIDEVTYPE_JOYSTICK, DIEDFL_ATTACHEDONLY)
    L "enum joy " & en.GetCount & " " & E()
    Set it = en.GetItem(3)
    L "item0 " & E()
    Set kb = di.CreateDevice("GUID_SysKeyboard")
    L "kb " & E()
    Set ms = di.CreateDevice("GUID_SysMouse")
    L "ms " & E()
    Set kb2 = di.CreateDevice("{6F1D2B61-D5A0-11CF-BFC7-444553540000}")
    L "kb guid " & E()
    Set kb2 = di.CreateDevice("GUID_Nothing")
    L "bad " & E()
    Dim ks As DIKEYBOARDSTATE
    kb.GetDeviceStateKeyboard ks
    L "state before format " & E()
    kb.SetCommonDataFormat DIFORMAT_KEYBOARD
    L "format " & E()
    kb.GetDeviceStateKeyboard ks
    L "state before acquire " & E()
    kb.SetCooperativeLevel Me.hWnd, DISCL_NONEXCLUSIVE Or DISCL_BACKGROUND
    L "coop " & E()
    kb.GetCapabilities c
    L "caps " & Hex(c.lFlags) & " " & Hex(c.lDevType) & " " & c.lAxes & " " & c.lButtons & " " & c.lPOVs & " " & E()
    Dim pl As DIPROPLONG
    pl.lHow = DIPH_DEVICE: pl.lSize = Len(pl): pl.lHeaderSize = 16
    pl.lData = 32
    kb.SetProperty "DIPROP_BUFFERSIZE", pl
    L "setprop " & E()
    pl.lData = 0
    kb.GetProperty "DIPROP_BUFFERSIZE", pl
    L "getprop " & pl.lData & " " & E()
    kb.Acquire
    L "acquire " & E()
    kb.Acquire
    L "acquire2 " & E()
    ev = dx.CreateEvent(Me)
    kb.SetEventNotification ev
    L "notify " & E()
    kb.GetDeviceStateKeyboard ks
    L "state " & E() & " a=" & ks.key(DIK_A)
    Dim md As DIMOUSESTATE
    ms.GetDeviceStateMouse md
    L "mouse noformat " & E()
    ms.SetCommonDataFormat DIFORMAT_MOUSE
    ms.SetCooperativeLevel Me.hWnd, DISCL_NONEXCLUSIVE Or DISCL_BACKGROUND
    ms.Acquire
    ms.GetDeviceStateMouse md
    L "mouse " & md.x & " " & md.y & " " & md.z & " " & md.buttons(0) & " " & E()
    ms.GetCapabilities c
    L "mcaps " & Hex(c.lFlags) & " " & Hex(c.lDevType) & " " & c.lAxes & " " & c.lButtons & " " & E()
    Dim inf As DirectInputDeviceInstance
    Set inf = kb.GetDeviceInfo
    L "info " & inf.GetProductName & " " & E()
    Dim od(0 To 9) As DIDEVICEOBJECTDATA
    L "data none " & kb.GetDeviceData(od, 0) & " " & E()
    ticks = 0
    Open App.Path & "\ready.txt" For Output As #3: Close #3
End Sub

Private Sub Timer1_Timer()
    Dim ks As DIKEYBOARDSTATE, n As Long, i As Long, od(0 To 9) As DIDEVICEOBJECTDATA
    On Error Resume Next
    ticks = ticks + 1
    kb.GetDeviceStateKeyboard ks
    For i = 0 To 255
        If ks.key(i) <> 0 And InStr(down, "," & i & ",") = 0 Then down = down & "," & i & ",": seen = seen & " " & Hex(i) & "=" & ks.key(i)
    Next
    n = kb.GetDeviceData(od, DIGDD_DEFAULT)
    For i = 0 To n - 1
        bufd = bufd & " " & Hex(od(i).lOfs) & ":" & Hex(od(i).lData) & ":" & (od(i).lSequence > 0)
    Next
    If ticks = 200 Then
        L "seen" & seen
        L "buffered" & bufd
        L "fired>0 " & (fired > 0)
        kb.Unacquire
        L "unacquire " & E()
        kb.GetDeviceStateKeyboard ks
        L "state unacquired " & E()
        L "data unacquired " & kb.GetDeviceData(od, 0) & " " & E()
        L "end"
        Close #f
        Unload Me
    End If
End Sub
