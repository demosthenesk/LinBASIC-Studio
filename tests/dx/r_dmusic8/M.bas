Attribute VB_Name = "M"
' Phase 20.3 rd39: DirectMusic of DirectX 8 - InitAudio, the default audio path, a path of 3D and its buffer,
' PlaySegmentEx / StopEx, a segment of a WAV file of our own, the notifications
Public dx As New DirectX8, fo As Integer
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Sub Wait(ms As Long)
    Dim t As Single
    t = Timer
    Do While (Timer - t) * 1000 < ms
        DoEvents
        Sleep 10
    Loop
End Sub
Sub Notes(perf As DirectMusicPerformance8, tag As String)
    Dim m As DMUS_NOTIFICATION_PMSG, s As String
    Do While perf.GetNotificationPMSG(m)
        s = s & " " & m.lNotificationType & "/" & m.lNotificationOption
    Loop
    L tag & ":" & s
End Sub
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim ld As DirectMusicLoader8, seg As DirectMusicSegment8, wv As DirectMusicSegment8, perf As DirectMusicPerformance8
    Dim st As DirectMusicSegmentState8, ap As DMUS_AUDIOPARAMS, ds As DirectSound8
    Set ld = dx.DirectMusicLoaderCreate()
    L "loader " & E()
    Set seg = ld.LoadSegment(App.Path & "\t36.mid")
    L "seg " & E() & " len " & seg.GetLength
    Set wv = ld.LoadSegment(App.Path & "\t39.wav")
    L "wav " & E() & " len " & wv.GetLength & " rep " & wv.GetRepeats
    Set perf = dx.DirectMusicPerformanceCreate()
    perf.InitAudio 0, DMUS_AUDIOF_ALL, ap, ds, DMUS_APATH_SHARED_STEREOPLUSREVERB, 64
    L "initaudio " & E() & " " & (ds Is Nothing)
    perf.InitAudio 0, DMUS_AUDIOF_ALL, ap, ds, DMUS_APATH_SHARED_STEREOPLUSREVERB, 64
    L "again " & E()
    Dim dp As DirectMusicAudioPath8, p3 As DirectMusicAudioPath8, b3 As DirectSound3DBuffer8, sb As DirectSoundSecondaryBuffer8
    Set dp = perf.GetDefaultAudioPath()
    L "default " & E() & " " & (dp Is Nothing)
    Set p3 = perf.CreateStandardAudioPath(DMUS_APATH_DYNAMIC_3D, 64, True)
    L "path3d " & E()
    Set b3 = p3.GetObjectinPath(DMUS_PCHANNEL_ALL, DMUS_PATH_BUFFER, 0, GUID_ALL, 0, IID_DirectSound3DBuffer)
    L "3dbuffer " & E() & " " & (b3 Is Nothing)
    Set sb = p3.GetObjectinPath(DMUS_PCHANNEL_ALL, DMUS_PATH_BUFFER, 0, GUID_ALL, 0, IID_DirectSoundSecondaryBuffer)
    L "buffer " & E() & " " & (sb Is Nothing)
    b3.SetPosition 2, 0, 0, DS3D_IMMEDIATE
    L "setpos " & E()
    p3.SetVolume -300, 0
    L "pathvol " & E()
    p3.SetVolume 100, 0
    L "pathvol+ " & E()
    perf.AddNotificationType DMUS_NOTIFY_ON_SEGMENT
    seg.Download perf
    L "download " & E()
    seg.SetLength 1536
    Set st = perf.PlaySegmentEx(seg, 0, 0, Nothing, p3)
    L "play " & E() & " " & (st Is Nothing)
    Wait 100
    L "playing " & perf.IsPlaying(seg, Nothing) & " " & E()
    Wait 1200
    L "after " & perf.IsPlaying(seg, Nothing) & " " & E()
    Notes perf, "seg"
    Set st = perf.PlaySegmentEx(wv, DMUS_SEGF_SECONDARY, 0, Nothing, Nothing)
    L "playwav " & E()
    Wait 100
    L "wavplaying " & perf.IsPlaying(wv, Nothing) & " " & E()
    perf.StopEx wv, 0, 0
    Wait 100
    L "wavstopped " & perf.IsPlaying(wv, Nothing) & " " & E()
    Notes perf, "wav"
    Set st = perf.PlaySegmentEx(seg, 0, 0, Nothing, Nothing)
    Wait 100
    perf.StopEx st, 0, 0
    Wait 100
    L "stopstate " & perf.IsPlaying(seg, Nothing) & " " & E()
    Set st = perf.PlaySegmentEx(seg, 0, 0, Nothing, p3)
    Wait 100
    perf.StopEx p3, 0, 0
    Wait 100
    L "stoppath " & perf.IsPlaying(seg, Nothing) & " " & E()
    Notes perf, "stops"
    Dim nm As String
    nm = seg.GetName
    L "name " & E() & " [" & nm & "]"
    perf.CloseDown
    L "closedown " & E()
    L "end"
    Close #fo
End Sub
