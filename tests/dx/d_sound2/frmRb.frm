VERSION 5.00
Begin VB.Form frmRb
   Caption         =   "Rb"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1000
   ScaleWidth      =   2000
   StartUpPosition =   0  'Manual
End
Attribute VB_Name = "frmRb"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim dx As New DirectX7, ds As DirectSound, f As Integer

Function E() As String
    E = Err.Number & " (" & Hex(Err.Number) & ")"
    Err.Clear
End Function

Function Dump(b() As Byte, n As Long) As String
    Dim i As Long, s As String
    For i = 0 To n - 1: s = s & " " & b(i): Next
    Dump = s
End Function

Private Sub Form_Load()
    Dim d As DSBUFFERDESC, w As WAVEFORMATEX, b As DirectSoundBuffer, i As Long
    Dim src(0 To 199) As Byte, rb(0 To 199) As Byte, big(0 To 199) As Byte
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    Set ds = dx.DirectSoundCreate("")
    ds.SetCooperativeLevel Me.hWnd, DSSCL_PRIORITY
    d.lFlags = 0: d.lBufferBytes = 100
    w.nFormatTag = WAVE_FORMAT_PCM: w.nChannels = 1: w.lSamplesPerSec = 8000: w.nBitsPerSample = 8
    w.nBlockAlign = 1: w.lAvgBytesPerSec = 8000
    Set b = ds.CreateSoundBuffer(d, w)
    Print #f, "create " & E()
    b.ReadBuffer 0, 16, rb(0), DSBLOCK_DEFAULT
    Print #f, "fresh" & Dump(rb, 16) & " " & E()
    For i = 0 To 199: src(i) = (i * 7 + 1) Mod 256: Next
    b.WriteBuffer 0, 16, src(0), DSBLOCK_DEFAULT
    Print #f, "write " & E()
    b.ReadBuffer 0, 16, rb(0), DSBLOCK_DEFAULT
    Print #f, "read0" & Dump(rb, 16) & " " & E()
    b.ReadBuffer 4, 8, rb(0), DSBLOCK_DEFAULT
    Print #f, "read4" & Dump(rb, 16) & " " & E()
    b.WriteBuffer 50, 16, src(0), DSBLOCK_DEFAULT
    b.ReadBuffer 50, 16, rb(0), DSBLOCK_DEFAULT
    Print #f, "read50" & Dump(rb, 70) & " " & E()
    b.ReadBuffer 0, 0, big(0), DSBLOCK_ENTIREBUFFER
    Print #f, "entire" & Dump(big, 70) & " " & E()
    b.WriteBuffer 92, 16, src(0), DSBLOCK_DEFAULT
    b.ReadBuffer 92, 16, rb(0), DSBLOCK_DEFAULT
    Print #f, "wrap" & Dump(rb, 110) & " " & E()
    b.ReadBuffer 0, 0, big(0), DSBLOCK_ENTIREBUFFER
    Print #f, "entire2" & Dump(big, 100) & " " & E()
    Close #f
    Unload Me
End Sub
