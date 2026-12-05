VERSION 5.00
Begin VB.Form frmDs
   Caption         =   "Ds"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   StartUpPosition =   0  'Manual
End
Attribute VB_Name = "frmDs"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Implements DirectXEvent
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Dim dx As New DirectX7, ds As DirectSound, f As Integer, ev As Long, fired As String

Private Sub DirectXEvent_DXCallback(ByVal eventid As Long)
    fired = fired & "[" & (eventid = ev) & "]"
End Sub

Sub L(s As String)
    Print #f, s
End Sub

Function E() As String
    E = Err.Number & " (" & Hex(Err.Number) & ") " & Replace(Err.Description, vbLf, "|")
    Err.Clear
End Function

Sub Wait(ms As Long)
    Dim t As Single
    t = Timer
    Do While Timer - t < ms / 1000
        DoEvents
        Sleep 5
    Loop
End Sub

Function Pos(b As DirectSoundBuffer) As String
    Dim cu As DSCURSORS
    b.GetCurrentPosition cu
    Pos = cu.lPlay & "/" & cu.lWrite
End Function

Private Sub Form_Load()
    Dim d As DSBUFFERDESC, w As WAVEFORMATEX, b As DirectSoundBuffer, b2 As DirectSoundBuffer, b3 As DirectSoundBuffer
    Dim c As DSBCAPS, w2 As WAVEFORMATEX, cu As DSCURSORS, i As Long, t As String, p As Long, q As Long
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Me.Show
    On Error Resume Next
    Dim de As DirectSoundEnum
    Set de = dx.GetDSEnum
    L "enum " & de.GetCount & " " & E()
    L "enum1 " & de.GetDescription(1) & "|" & de.GetName(1) & "|" & de.GetGuid(1) & " " & E()
    L "enum0 " & de.GetDescription(0) & " " & E()
    Set ds = dx.DirectSoundCreate("")
    L "create " & E()
    Set b = ds.CreateSoundBufferFromFile(App.Path & "\t.wav", d, w)
    L "before coop " & E() & " " & (b Is Nothing)
    ds.SetCooperativeLevel Me.hWnd, DSSCL_PRIORITY
    L "coop " & E()
    d.lFlags = 0
    Set b = ds.CreateSoundBufferFromFile(App.Path & "\t.wav", d, w)
    L "fromfile " & E() & " d: " & Hex(d.lFlags) & " " & d.lBufferBytes & " w: " & w.nFormatTag & " " & w.nChannels & " " & w.lSamplesPerSec & " " & w.lAvgBytesPerSec & " " & w.nBlockAlign & " " & w.nBitsPerSample & " " & w.nSize
    b.GetCaps c
    L "caps " & Hex(c.lFlags) & " " & c.lBufferBytes & " " & E()
    b.GetFormat w2
    L "format " & w2.nFormatTag & " " & w2.nChannels & " " & w2.lSamplesPerSec & " " & w2.lAvgBytesPerSec & " " & w2.nBlockAlign & " " & w2.nBitsPerSample & " " & w2.nSize & " " & E()
    L "freq " & b.GetFrequency & " " & E()
    L "vol " & b.GetVolume & " " & E()
    L "pan " & b.GetPan & " " & E()
    b.SetVolume -500
    L "setvol nocaps " & E()
    b.SetFrequency 11025
    L "setfreq nocaps " & E()
    b.SetPan 100
    L "setpan nocaps " & E()
    L "status " & b.GetStatus & " " & E()
    L "pos0 " & Pos(b) & " " & E()
    b.Play DSBPLAY_DEFAULT
    L "play " & E() & " status=" & b.GetStatus
    Wait 100
    b.GetCurrentPosition cu
    L "after100 play>0=" & (cu.lPlay > 0) & " play<6000=" & (cu.lPlay < 6000) & " lead=" & (cu.lWrite - cu.lPlay) & " status=" & b.GetStatus
    Wait 700
    L "after end status=" & b.GetStatus & " pos=" & Pos(b)
    b.SetCurrentPosition 1000
    L "setpos " & Pos(b) & " " & E()
    b.SetCurrentPosition 1001
    L "setpos odd " & Pos(b) & " " & E()
    b.SetCurrentPosition 999999
    L "setpos big " & Pos(b) & " " & E()
    b.SetCurrentPosition 22050
    L "setpos end " & Pos(b) & " " & E()
    b.SetCurrentPosition 0
    b.Play DSBPLAY_LOOPING
    L "loop status=" & b.GetStatus & " " & E()
    Wait 700
    L "loop after700 status=" & b.GetStatus
    b.Stop
    b.GetCurrentPosition cu
    L "stop status=" & b.GetStatus & " pos>0 " & (cu.lPlay > 0) & " " & E()
    b.Stop
    L "stop2 " & E()
    b.Play 0
    b.Stop
    b.GetCurrentPosition cu
    p = cu.lPlay
    b.Play 0
    Wait 50
    b.GetCurrentPosition cu
    L "resume from stop: " & (cu.lPlay > p) & " " & (p > 0)
    b.Stop
    ' a buffer with the controls
    d.lFlags = DSBCAPS_CTRLVOLUME Or DSBCAPS_CTRLPAN Or DSBCAPS_CTRLFREQUENCY Or DSBCAPS_CTRLPOSITIONNOTIFY
    d.lBufferBytes = 8000
    w.nFormatTag = WAVE_FORMAT_PCM: w.nChannels = 1: w.lSamplesPerSec = 8000: w.nBitsPerSample = 8
    w.nBlockAlign = 1: w.lAvgBytesPerSec = 8000: w.nSize = 0
    Set b2 = ds.CreateSoundBuffer(d, w)
    L "create2 " & E() & " d: " & Hex(d.lFlags) & " " & d.lBufferBytes
    b2.GetCaps c
    L "caps2 " & Hex(c.lFlags) & " " & c.lBufferBytes & " " & E()
    b2.SetVolume -500
    L "vol " & b2.GetVolume & " " & E()
    b2.SetVolume 1
    L "vol 1 " & b2.GetVolume & " " & E()
    b2.SetVolume -10001
    L "vol -10001 " & b2.GetVolume & " " & E()
    b2.SetPan 3000
    L "pan " & b2.GetPan & " " & E()
    b2.SetPan 10001
    L "pan 10001 " & b2.GetPan & " " & E()
    b2.SetFrequency 22050
    L "freq " & b2.GetFrequency & " " & E()
    b2.SetFrequency 50
    L "freq 50 " & b2.GetFrequency & " " & E()
    b2.SetFrequency 0
    L "freq 0 " & b2.GetFrequency & " " & E()
    Dim bytes(0 To 7999) As Byte, rb(0 To 109) As Byte   ' (ReadBuffer 100, 10: dx7vb writes at rb(100))
    For i = 0 To 7999: bytes(i) = (i Mod 251): Next
    b2.WriteBuffer 0, 8000, bytes(0), DSBLOCK_DEFAULT
    L "write " & E()
    b2.ReadBuffer 100, 10, rb(0), DSBLOCK_DEFAULT
    L "read " & rb(0) & " " & rb(1) & " " & rb(9) & " " & E()
    b2.WriteBuffer 7990, 20, bytes(0), DSBLOCK_DEFAULT
    L "write wrap " & E()
    b2.ReadBuffer 0, 10, rb(0), DSBLOCK_DEFAULT
    L "read wrap " & rb(0) & " " & rb(9) & " " & E()
    b2.WriteBuffer 0, 0, bytes(0), DSBLOCK_ENTIREBUFFER
    L "write entire " & E()
    b2.WriteBuffer 0, 9000, bytes(0), DSBLOCK_DEFAULT
    L "write big " & E()
    ' notifications
    ev = dx.CreateEvent(Me)
    L "event " & (ev <> 0) & " " & E()
    Dim pn(0 To 1) As DSBPOSITIONNOTIFY
    pn(0).lOffset = 4000: pn(0).hEventNotify = ev
    pn(1).lOffset = DSBPN_OFFSETSTOP: pn(1).hEventNotify = ev
    b2.SetNotificationPositions 2, pn()
    L "notify " & E()
    b2.SetFrequency 0
    b2.SetCurrentPosition 0
    b2.Play 0
    Wait 300
    L "fired300 " & fired
    Wait 1200
    L "fired1500 " & fired & " status=" & b2.GetStatus
    fired = ""
    dx.SetEvent ev
    L "setevent now " & fired
    Wait 200
    L "setevent later " & fired
    b2.Play 0
    L "notify while playing " & E()
    b2.SetNotificationPositions 2, pn()
    L "notify while playing " & E()
    b2.Stop
    ' duplicate
    Set b3 = ds.DuplicateSoundBuffer(b2)
    L "dup " & E() & " freq=" & b3.GetFrequency & " vol=" & b3.GetVolume
    b3.ReadBuffer 100, 10, rb(0), DSBLOCK_DEFAULT
    L "dup read " & rb(0) & " " & E()
    ' primary, bad ones
    Dim d3 As DSBUFFERDESC, w3 As WAVEFORMATEX, pb As DirectSoundBuffer
    d3.lFlags = DSBCAPS_PRIMARYBUFFER
    Set pb = ds.CreateSoundBuffer(d3, w3)
    L "primary " & E()
    pb.GetFormat w2
    L "primary format " & w2.nChannels & " " & w2.lSamplesPerSec & " " & w2.nBitsPerSample & " " & E()
    pb.GetCaps c
    L "primary caps " & Hex(c.lFlags) & " " & c.lBufferBytes & " " & E()
    w.nChannels = 0
    d.lBufferBytes = 8000
    Set b3 = ds.CreateSoundBuffer(d, w)
    L "bad channels " & E()
    w.nChannels = 1
    d.lBufferBytes = 2
    Set b3 = ds.CreateSoundBuffer(d, w)
    L "tiny " & E()
    d.lBufferBytes = 0
    Set b3 = ds.CreateSoundBuffer(d, w)
    L "zero " & E()
    Set b3 = ds.CreateSoundBufferFromFile(App.Path & "\none.wav", d, w)
    L "nofile " & E()
    L "speaker " & Hex(ds.GetSpeakerConfig) & " " & E()
    Dim dc As DSCAPS
    ds.GetCaps dc
    L "dscaps " & Hex(dc.lFlags) & " " & dc.lMinSecondarySampleRate & " " & dc.lMaxSecondarySampleRate & " " & dc.lPrimaryBuffers & " " & E()
    dx.DestroyEvent ev
    L "destroy " & E()
    dx.SetEvent ev
    L "setevent destroyed " & E()
    L "end"
    Close #f
    Unload Me
End Sub
