Attribute VB_Name = "M"
' Phase 20.6 rd52 (r_dsfx): the effects of DirectSound 8 - SetFX (the 9 standard effects, the results, the errors),
' GetObjectInPath, the parameters of each effect (defaults, set and read again, out of range), I3DL2 presets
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
    Dim ds As DirectSound8, b As DirectSoundSecondaryBuffer8, b2 As DirectSoundSecondaryBuffer8
    Dim fx(8) As DSEFFECTDESC, r() As Long, i As Long, s As String, o As Object
    Form1.Show
    Set ds = dx.DirectSoundCreate("")
    ds.SetCooperativeLevel Form1.hWnd, DSSCL_PRIORITY
    L "ds " & E()
    Set b = MakeBuf(ds, DSBCAPS_CTRLFX, 16, 1000)
    L "buf " & E()
    fx(0).guidDSFXClass = DSFX_STANDARD_GARGLE
    fx(1).guidDSFXClass = DSFX_STANDARD_CHORUS
    fx(2).guidDSFXClass = DSFX_STANDARD_FLANGER
    fx(3).guidDSFXClass = DSFX_STANDARD_ECHO
    fx(4).guidDSFXClass = DSFX_STANDARD_DISTORTION
    fx(5).guidDSFXClass = DSFX_STANDARD_COMPRESSOR
    fx(6).guidDSFXClass = DSFX_STANDARD_PARAMEQ
    fx(7).guidDSFXClass = DSFX_STANDARD_WAVES_REVERB
    fx(8).guidDSFXClass = DSFX_STANDARD_I3DL2REVERB
    L "guid " & fx(0).guidDSFXClass & " " & fx(7).guidDSFXClass
    ReDim r(8)
    b.SetFX 9, fx, r
    s = ""
    For i = 0 To 8: s = s & " " & r(i): Next
    L "setfx9 " & E() & " results" & s & " ub " & UBound(r)
    ' the parameters of each, their defaults
    Dim ga As DSFXGARGLE, ch As DSFXCHORUS, fl As DSFXFLANGER, ec As DSFXECHO, di As DSFXDISTORTION
    Dim co As DSFXCOMPRESSOR, pe As DSFXPARAMEQ, wr As DSFXWAVESREVERB, i3 As DSFXI3DL2REVERB
    Dim oga As DirectSoundFXGargle8, och As DirectSoundFXChorus8, ofl As DirectSoundFXFlanger8, oec As DirectSoundFXEcho8
    Dim odi As DirectSoundFXDistortion8, oco As DirectSoundFXCompressor8, ope As DirectSoundFXParamEq8
    Dim owr As DirectSoundFXWavesReverb8, oi3 As DirectSoundFXI3DL2Reverb8
    Set oga = b.GetObjectinPath(DSFX_STANDARD_GARGLE, 0, IID_DirectSoundFXGargle)
    L "gargle obj " & E() & " " & TypeName(oga)
    ga = oga.GetAllParameters
    L "gargle " & E() & " " & ga.lRateHz & " " & ga.lWaveShape
    Set och = b.GetObjectinPath(DSFX_STANDARD_CHORUS, 0, IID_DirectSoundFXChorus)
    ch = och.GetAllParameters
    L "chorus " & E() & " " & F(ch.fWetDryMix) & " " & F(ch.fDepth) & " " & F(ch.fFeedback) & " " & F(ch.fFrequency) & " " & ch.lWaveform & " " & F(ch.fDelay) & " " & ch.lPhase
    Set ofl = b.GetObjectinPath(DSFX_STANDARD_FLANGER, 0, IID_DirectSoundFXFlanger)
    fl = ofl.GetAllParameters
    L "flanger " & E() & " " & F(fl.fWetDryMix) & " " & F(fl.fDepth) & " " & F(fl.fFeedback) & " " & F(fl.fFrequency) & " " & fl.lWaveform & " " & F(fl.fDelay) & " " & fl.lPhase
    Set oec = b.GetObjectinPath(DSFX_STANDARD_ECHO, 0, IID_DirectSoundFXEcho)
    ec = oec.GetAllParameters
    L "echo " & E() & " " & F(ec.fWetDryMix) & " " & F(ec.fFeedback) & " " & F(ec.fLeftDelay) & " " & F(ec.fRightDelay) & " " & ec.lPanDelay
    Set odi = b.GetObjectinPath(DSFX_STANDARD_DISTORTION, 0, IID_DirectSoundFXDistortion)
    di = odi.GetAllParameters
    L "distortion " & E() & " " & F(di.fGain) & " " & F(di.fEdge) & " " & F(di.fPostEQCenterFrequency) & " " & F(di.fPostEQBandwidth) & " " & F(di.fPreLowpassCutoff)
    Set oco = b.GetObjectinPath(DSFX_STANDARD_COMPRESSOR, 0, IID_DirectSoundFXCompressor)
    co = oco.GetAllParameters
    L "compressor " & E() & " " & F(co.fGain) & " " & F(co.fAttack) & " " & F(co.fRelease) & " " & F(co.fThreshold) & " " & F(co.fRatio) & " " & F(co.fPredelay)
    Set ope = b.GetObjectinPath(DSFX_STANDARD_PARAMEQ, 0, IID_DirectSoundFXParamEq)
    pe = ope.GetAllParameters
    L "parameq " & E() & " " & F(pe.fCenter) & " " & F(pe.fBandwidth) & " " & F(pe.fGain)
    Set owr = b.GetObjectinPath(DSFX_STANDARD_WAVES_REVERB, 0, IID_DirectSoundFXWavesReverb)
    wr = owr.GetAllParameters
    L "wavesreverb " & E() & " " & F(wr.fInGain) & " " & F(wr.fReverbMix) & " " & F(wr.fReverbTime) & " " & F(wr.fHighFreqRTRatio)
    Set oi3 = b.GetObjectinPath(DSFX_STANDARD_I3DL2REVERB, 0, IID_DirectSoundFXI3DL2REVERB)
    i3 = oi3.GetAllParameters
    L "i3dl2 " & E() & " " & i3.lRoom & " " & i3.lRoomHF & " " & F(i3.fRoomRolloffFactor) & " " & F(i3.fDecayTime) & " " & F(i3.fDecayHFRatio) & " " & i3.lReflections & " " & F(i3.fReflectionsDelay) & " " & i3.lReverb & " " & F(i3.fReverbDelay) & " " & F(i3.fDiffusion) & " " & F(i3.fDensity) & " " & F(i3.fHFReference)
    L "i3dl2 preset " & oi3.GetPreset & " " & E() & " quality " & oi3.GetQuality & " " & E()
    ' set and read again
    ga.lRateHz = 50: ga.lWaveShape = 1: oga.SetAllParameters ga
    ga = oga.GetAllParameters
    L "gargle set " & E() & " " & ga.lRateHz & " " & ga.lWaveShape
    ga.lRateHz = 0: oga.SetAllParameters ga
    L "gargle bad " & E()
    ga.lRateHz = 1001: oga.SetAllParameters ga
    L "gargle bad2 " & E() & " " & oga.GetAllParameters.lRateHz
    ch.fWetDryMix = 25.5: ch.fDepth = 50: ch.fFeedback = -20: ch.fFrequency = 3.3: ch.lWaveform = 0: ch.fDelay = 7: ch.lPhase = 4
    och.SetAllParameters ch
    ch = och.GetAllParameters
    L "chorus set " & E() & " " & F(ch.fWetDryMix) & " " & F(ch.fDepth) & " " & F(ch.fFeedback) & " " & F(ch.fFrequency) & " " & ch.lWaveform & " " & F(ch.fDelay) & " " & ch.lPhase
    ch.fDelay = 21: och.SetAllParameters ch
    L "chorus bad " & E()
    fl.fDelay = 5: ofl.SetAllParameters fl
    L "flanger bad " & E()
    ec.fLeftDelay = 100: ec.fRightDelay = 2000: ec.lPanDelay = 1: ec.fFeedback = 40: oec.SetAllParameters ec
    ec = oec.GetAllParameters
    L "echo set " & E() & " " & F(ec.fWetDryMix) & " " & F(ec.fFeedback) & " " & F(ec.fLeftDelay) & " " & F(ec.fRightDelay) & " " & ec.lPanDelay
    ec.fLeftDelay = 0: oec.SetAllParameters ec
    L "echo bad " & E()
    di.fGain = -30: di.fEdge = 75: oDiSet odi, di
    co.fRatio = 0.5: oco.SetAllParameters co
    L "compressor bad " & E()
    co.fRatio = 4: co.fThreshold = -30: oco.SetAllParameters co
    co = oco.GetAllParameters
    L "compressor set " & E() & " " & F(co.fThreshold) & " " & F(co.fRatio)
    pe.fCenter = 1000: pe.fBandwidth = 12: pe.fGain = -6: ope.SetAllParameters pe
    pe = ope.GetAllParameters
    L "parameq set " & E() & " " & F(pe.fCenter) & " " & F(pe.fBandwidth) & " " & F(pe.fGain)
    pe.fCenter = 20000: ope.SetAllParameters pe
    L "parameq bad " & E()
    wr.fReverbTime = 1000: wr.fHighFreqRTRatio = 0.5: owr.SetAllParameters wr
    wr = owr.GetAllParameters
    L "wavesreverb set " & E() & " " & F(wr.fReverbTime) & " " & F(wr.fHighFreqRTRatio)
    wr.fReverbTime = 0: owr.SetAllParameters wr
    L "wavesreverb bad " & E()
    oi3.SetPreset DSFX_I3DL2_ENVIRONMENT_PRESET_CONCERTHALL
    i3 = oi3.GetAllParameters
    L "i3dl2 hall " & E() & " " & oi3.GetPreset & " " & i3.lRoom & " " & i3.lRoomHF & " " & F(i3.fRoomRolloffFactor) & " " & F(i3.fDecayTime) & " " & F(i3.fDecayHFRatio) & " " & i3.lReflections & " " & F(i3.fReflectionsDelay) & " " & i3.lReverb & " " & F(i3.fReverbDelay) & " " & F(i3.fDiffusion) & " " & F(i3.fDensity) & " " & F(i3.fHFReference)
    oi3.SetPreset DSFX_I3DL2_ENVIRONMENT_PRESET_PLATE
    i3 = oi3.GetAllParameters
    L "i3dl2 plate " & E() & " " & oi3.GetPreset & " " & i3.lRoom & " " & i3.lRoomHF & " " & F(i3.fDecayTime) & " " & F(i3.fDecayHFRatio) & " " & i3.lReflections & " " & F(i3.fReflectionsDelay) & " " & i3.lReverb & " " & F(i3.fReverbDelay) & " " & F(i3.fDiffusion) & " " & F(i3.fDensity)
    oi3.SetPreset 30
    L "i3dl2 bad preset " & E()
    i3.lRoom = -2000: oi3.SetAllParameters i3
    L "i3dl2 set " & E() & " preset " & oi3.GetPreset
    oi3.SetQuality 3
    L "i3dl2 quality " & E() & " " & oi3.GetQuality
    oi3.SetQuality 4
    L "i3dl2 quality bad " & E()
    ' GetObjectInPath errors
    Set o = b.GetObjectinPath(DSFX_STANDARD_GARGLE, 1, IID_DirectSoundFXGargle)
    L "path index 1 " & E()
    Set o = b.GetObjectinPath(DSFX_STANDARD_GARGLE, 0, IID_DirectSoundFXEcho)
    L "path wrong iid " & E()
    Set o = b.GetObjectinPath("GUID_ALL", 3, IID_DirectSoundFXEcho)
    L "path all 3 " & E() & " " & TypeName(o)
    ' the guids as {...}
    Set o = b.GetObjectinPath("{DAFD8210-5711-4B91-9FE3-F75B7AE279BF}", 0, IID_DirectSoundFXGargle)
    L "path braces " & E() & " " & TypeName(o)
    ' SetFX while playing, while locked, without CTRLFX, a short buffer, 8 bits, none, an unknown guid
    b.Play DSBPLAY_LOOPING
    b.SetFX 9, fx, r
    L "setfx playing " & E()
    b.Stop
    Dim f1(0) As DSEFFECTDESC
    f1(0).guidDSFXClass = DSFX_STANDARD_ECHO
    ReDim r(0)
    b.SetFX 1, f1, r
    L "setfx 1 " & E() & " " & r(0)
    Set o = b.GetObjectinPath(DSFX_STANDARD_GARGLE, 0, IID_DirectSoundFXGargle)
    L "old gargle gone " & E()
    ec = oec.GetAllParameters
    L "old echo obj " & E() & " " & F(ec.fLeftDelay)
    b.SetFX 0, f1, r
    L "setfx 0 " & E()
    Set o = b.GetObjectinPath(DSFX_STANDARD_ECHO, 0, IID_DirectSoundFXEcho)
    L "after none " & E()
    Set b2 = MakeBuf(ds, 0, 16, 1000)
    b2.SetFX 1, f1, r
    L "no ctrlfx " & E()
    Set b2 = MakeBuf(ds, DSBCAPS_CTRLFX, 16, 100)
    L "short buf " & E()
    b2.SetFX 1, f1, r
    L "short setfx " & E() & " " & r(0)
    Set b2 = MakeBuf(ds, DSBCAPS_CTRLFX, 8, 1000)
    b2.SetFX 1, f1, r
    L "8 bits " & E() & " " & r(0)
    Set b2 = MakeBuf(ds, DSBCAPS_CTRLFX Or DSBCAPS_CTRLFREQUENCY, 16, 1000)
    L "ctrlfx+freq " & E()
    f1(0).guidDSFXClass = "{11111111-2222-3333-4444-555555555555}"
    Set b2 = MakeBuf(ds, DSBCAPS_CTRLFX, 16, 1000)
    b2.SetFX 1, f1, r
    L "unknown " & E() & " " & r(0)
    f1(0).guidDSFXClass = DSFX_STANDARD_ECHO: f1(0).lFlags = DSFX_LOCHARDWARE
    b2.SetFX 1, f1, r
    L "hardware " & E() & " " & r(0)
    f1(0).lFlags = DSFX_LOCSOFTWARE
    b2.SetFX 1, f1, r
    L "software " & E() & " " & r(0)
    b2.SetFX 2, f1, r
    L "count 2 of 1 " & E()
    L "end"
    Close #fo
    Unload Form1
End Sub
Sub oDiSet(odi As DirectSoundFXDistortion8, di As DSFXDISTORTION)
    odi.SetAllParameters di
    di = odi.GetAllParameters
    L "distortion set " & E() & " " & F(di.fGain) & " " & F(di.fEdge)
    di.fPostEQCenterFrequency = 50: odi.SetAllParameters di
    L "distortion bad " & E()
End Sub
