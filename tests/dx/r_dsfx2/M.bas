Attribute VB_Name = "M"
' Phase 20.6 rd53 (r_dsfx2): the effects of DirectSound 8 - each call alone: GetPreset/GetQuality of a new I3DL2 reverb, after
' SetAllParameters, the presets one by one; gargle set; the result codes left in the array on an error
Public dx As New DirectX8, fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function F(x As Single) As String
    F = Trim$(Str$(Round(x, 4)))
End Function
Function MakeBuf(ds As DirectSound8, ByVal flags As Long, ByVal bits As Integer, ByVal ms As Long) As DirectSoundSecondaryBuffer8
    Dim d As DSBUFFERDESC
    d.lFlags = flags
    d.fxFormat.nFormatTag = 1: d.fxFormat.nChannels = 2: d.fxFormat.lSamplesPerSec = 22050
    d.fxFormat.nBitsPerSample = bits: d.fxFormat.nBlockAlign = 2 * bits / 8
    d.fxFormat.lAvgBytesPerSec = 22050& * d.fxFormat.nBlockAlign
    d.lBufferBytes = d.fxFormat.lAvgBytesPerSec * ms / 1000
    Set MakeBuf = ds.CreateSoundBuffer(d)
End Function
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim ds As DirectSound8, b As DirectSoundSecondaryBuffer8, fx(1) As DSEFFECTDESC, r() As Long, v As Long, i As Long
    Dim oi3 As DirectSoundFXI3DL2Reverb8, i3 As DSFXI3DL2REVERB, oga As DirectSoundFXGargle8, ga As DSFXGARGLE
    Form1.Show
    Set ds = dx.DirectSoundCreate("")
    ds.SetCooperativeLevel Form1.hWnd, DSSCL_PRIORITY
    Set b = MakeBuf(ds, DSBCAPS_CTRLFX, 16, 1000)
    fx(0).guidDSFXClass = DSFX_STANDARD_I3DL2REVERB
    fx(1).guidDSFXClass = DSFX_STANDARD_GARGLE
    ReDim r(1)
    b.SetFX 2, fx, r
    L "setfx " & E() & " " & r(0) & " " & r(1)
    Set oi3 = b.GetObjectinPath(DSFX_STANDARD_I3DL2REVERB, 0, IID_DirectSoundFXI3DL2REVERB)
    Set oga = b.GetObjectinPath(DSFX_STANDARD_GARGLE, 0, IID_DirectSoundFXGargle)
    L "objs " & E()
    v = -7: v = oi3.GetPreset
    L "preset new " & E() & " " & v
    v = -7: v = oi3.GetQuality
    L "quality new " & E() & " " & v
    i3 = oi3.GetAllParameters
    i3.lRoom = -2000
    oi3.SetAllParameters i3
    L "setall " & E()
    v = -7: v = oi3.GetPreset
    L "preset after setall " & E() & " " & v
    For i = 0 To 29
        oi3.SetPreset i
        i3 = oi3.GetAllParameters
        v = -7: v = oi3.GetPreset
        L "p" & i & " " & E() & " " & v & " " & i3.lRoom & " " & i3.lRoomHF & " " & F(i3.fRoomRolloffFactor) & " " & F(i3.fDecayTime) & " " & F(i3.fDecayHFRatio) & " " & i3.lReflections & " " & F(i3.fReflectionsDelay) & " " & i3.lReverb & " " & F(i3.fReverbDelay) & " " & F(i3.fDiffusion) & " " & F(i3.fDensity) & " " & F(i3.fHFReference)
    Next
    oi3.SetPreset -1
    L "preset -1 " & E()
    i3 = oi3.GetAllParameters
    i3.fDecayTime = 0.05: oi3.SetAllParameters i3
    L "decay .05 " & E()
    i3.fDecayTime = 0.1: oi3.SetAllParameters i3
    L "decay .1 " & E() & " " & F(oi3.GetAllParameters.fDecayTime)
    i3.fDecayTime = 20.1: oi3.SetAllParameters i3
    L "decay 20.1 " & E()
    i3.fDecayTime = 1: i3.fDecayHFRatio = 2.1: oi3.SetAllParameters i3
    L "hfratio 2.1 " & E()
    i3.fDecayHFRatio = 1: i3.fReflectionsDelay = 0.31: oi3.SetAllParameters i3
    L "refl .31 " & E()
    i3.fReflectionsDelay = 0.01: i3.fReverbDelay = 0.11: oi3.SetAllParameters i3
    L "revdelay .11 " & E()
    i3.fReverbDelay = 0.01: i3.lRoomHF = 1: oi3.SetAllParameters i3
    L "roomhf 1 " & E()
    v = -7: v = oi3.GetQuality
    L "quality " & E() & " " & v
    oi3.SetQuality 0
    L "setquality 0 " & E() & " " & oi3.GetQuality
    oi3.SetQuality 3
    L "setquality 3 " & E() & " " & oi3.GetQuality
    oi3.SetQuality 4
    L "setquality 4 " & E() & " " & oi3.GetQuality
    ga.lRateHz = 50: ga.lWaveShape = 1
    oga.SetAllParameters ga
    L "gargle set " & E()
    ga = oga.GetAllParameters
    L "gargle get " & E() & " " & ga.lRateHz & " " & ga.lWaveShape
    ga.lRateHz = 1000: ga.lWaveShape = 0: oga.SetAllParameters ga
    L "gargle 1000 " & E()
    ga.lRateHz = 1: ga.lWaveShape = 2: oga.SetAllParameters ga
    L "gargle shape 2 " & E()
    ga = oga.GetAllParameters
    L "gargle get " & E() & " " & ga.lRateHz & " " & ga.lWaveShape
    ' the results array on an error
    Dim f1(0) As DSEFFECTDESC
    ReDim r(0): r(0) = -1
    f1(0).guidDSFXClass = "{11111111-2222-3333-4444-555555555555}"
    b.SetFX 1, f1, r
    L "unknown " & E() & " " & r(0)
    r(0) = -1: f1(0).guidDSFXClass = "GUID_DSFX_STANDARD_ECHO": f1(0).lFlags = DSFX_LOCHARDWARE
    b.SetFX 1, f1, r
    L "hardware " & E() & " " & r(0)
    r(0) = -1: f1(0).lFlags = 0
    b.SetFX 1, f1, r
    L "name echo " & E() & " " & r(0)
    Dim r2() As Long
    b.SetFX 1, f1, r2
    L "results not dimmed " & E()
    ReDim r2(5)
    b.SetFX 1, f1, r2
    L "results 6 " & E() & " " & r2(0) & " " & r2(1) & " ub " & UBound(r2)
    L "end"
    Close #fo
    Unload Form1
End Sub
