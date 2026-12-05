Attribute VB_Name = "M"
' Phase 20.3 rd36: DirectMusic of DirectX 7 - a MIDI file of our own (mkmid.py): the loader, the segment, the
' performance (ports, volume, tempo, music time), playing, the notifications of the segment, stopping
Public dx As New DirectX7, fo As Integer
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
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim ld As DirectMusicLoader, seg As DirectMusicSegment, perf As DirectMusicPerformance, st As DirectMusicSegmentState
    Set ld = dx.DirectMusicLoaderCreate()
    L "loader " & E()
    ld.SetSearchDirectory App.Path
    L "dir " & E()
    Set seg = ld.LoadSegment(App.Path & "\t36.mid")
    L "seg " & E() & " " & (seg Is Nothing)
    seg.SetStandardMidiFile
    L "smf " & E()
    L "len " & seg.GetLength & " rep " & seg.GetRepeats & " start " & seg.GetStartPoint & " loop " & seg.GetLoopPointStart & " " & seg.GetLoopPointEnd
    Dim nf As DirectMusicSegment
    Set nf = ld.LoadSegment(App.Path & "\none.mid")
    L "missing " & E() & " " & (nf Is Nothing)
    Set perf = dx.DirectMusicPerformanceCreate()
    L "perf " & E()
    perf.Init Nothing, 0
    L "init " & E()
    L "ports " & (perf.GetPortCount > 0) & " " & E()
    perf.SetPort -1, 1
    L "setport " & E()
    perf.SetMasterAutoDownload True
    perf.SetMasterVolume -500
    L "vol " & perf.GetMasterVolume & " tempo " & perf.GetMasterTempo & " auto " & perf.GetMasterAutoDownload & " " & E()
    L "groove " & perf.GetMasterGrooveLevel & " prep " & perf.GetPrepareTime & " bump " & perf.GetBumperLength & " " & E()
    seg.Download perf
    L "download " & E()
    perf.AddNotificationType DMUS_NOTIFY_ON_SEGMENT
    L "notify " & E()
    Dim mt0 As Long, ct0 As Long, mt As Long, ct As Long
    mt0 = perf.GetMusicTime
    Set st = perf.PlaySegment(seg, 0, 0)
    L "play " & E() & " " & (st Is Nothing)
    Wait 100
    L "playing " & perf.IsPlaying(seg, Nothing) & " " & perf.IsPlaying(Nothing, st) & " " & E()
    L "state start " & (st.GetStartTime >= mt0) & " point " & st.GetStartPoint & " rep " & st.GetRepeats & " " & (st.GetSegment Is seg) & " " & E()
    mt = perf.GetMusicTime
    Wait 1000
    L "1s ~ " & Format((perf.GetMusicTime - mt) / 1536, "0.0") & " s of music (120 bpm)"
    Dim u As Long, tp As Double
    tp = perf.GetTempo(perf.GetMusicTime, u)
    L "tempo " & tp & " " & E()
    ct = perf.MusicToClockTime(st.GetStartTime + 1536)
    ct0 = perf.MusicToClockTime(st.GetStartTime)
    L "m2c 1536 = " & Format((ct - ct0) / 10000, "0") & " ms " & E()
    L "c2m " & (perf.ClockToMusicTime(ct) - st.GetStartTime) & " " & E()
    L "seek " & (st.GetSeek > 0) & " " & E()
    Wait 3500
    L "after " & perf.IsPlaying(seg, Nothing) & " " & E()
    Dim m As DMUS_NOTIFICATION_PMSG, n As Long
    Do While perf.GetNotificationPMSG(m)
        L "note type=" & m.lNotificationType & " opt=" & m.lNotificationOption
        n = n + 1
        If n > 20 Then Exit Do
    Loop
    L "notes " & E()
    seg.SetRepeats 2
    L "rep2 " & seg.GetRepeats & " " & E()
    Set st = perf.PlaySegment(seg, 0, 0)
    Wait 300
    perf.Stop seg, Nothing, 0, 0
    Wait 300
    L "stopped " & perf.IsPlaying(seg, Nothing) & " " & E()
    Do While perf.GetNotificationPMSG(m)
        L "note type=" & m.lNotificationType & " opt=" & m.lNotificationOption
        n = n + 1
        If n > 40 Then Exit Do
    Loop
    seg.SetStartPoint 3072
    L "startpt " & seg.GetStartPoint & " " & E()
    seg.SetLoopPoints 0, 1536
    L "looppts " & seg.GetLoopPointStart & " " & seg.GetLoopPointEnd & " " & E()
    seg.SetLength 4000
    L "setlen " & seg.GetLength & " " & E()
    seg.Unload perf
    L "unload " & E()
    perf.CloseDown
    L "closedown " & E()
    L "end"
    Close #fo
End Sub
