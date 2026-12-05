Attribute VB_Name = "M"
' Phase 20.3 rd38: DirectMusic of DirectX 7 - the members of the performance one by one (what each gives, which
' fail), the times of the clock, the ports, SendMIDIPMSG / SendNotePMSG, the time signature, Clone of a segment
Public dx As New DirectX7, fo As Integer
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim ld As DirectMusicLoader, seg As DirectMusicSegment, perf As DirectMusicPerformance, st As DirectMusicSegmentState
    Dim v As Long, b As Boolean, f As Single, i As Integer, d As Double, u As Long, s As String
    Set ld = dx.DirectMusicLoaderCreate()
    Set seg = ld.LoadSegment(App.Path & "\t36.mid")
    Set perf = dx.DirectMusicPerformanceCreate()
    v = perf.GetMasterVolume: L "vol0 " & v & " " & E()
    perf.Init Nothing, 0
    L "init " & E()
    v = perf.GetMasterVolume: L "vol " & v & " " & E()
    perf.SetMasterVolume -500: L "setvol " & E()
    v = perf.GetMasterVolume: L "vol " & v & " " & E()
    perf.SetMasterVolume -20000: L "setvol -20000 " & E()
    v = perf.GetMasterVolume: L "vol " & v & " " & E()
    perf.SetMasterVolume 0
    f = perf.GetMasterTempo: L "tempo " & f & " " & E()
    perf.SetMasterTempo 2: L "settempo " & E()
    f = perf.GetMasterTempo: L "tempo " & f & " " & E()
    perf.SetMasterTempo 200: L "settempo 200 " & E()
    perf.SetMasterTempo 1
    b = perf.GetMasterAutoDownload: L "auto " & b & " " & E()
    perf.SetMasterAutoDownload True
    b = perf.GetMasterAutoDownload: L "auto " & b & " " & E()
    i = perf.GetMasterGrooveLevel: L "groove " & i & " " & E()
    v = perf.GetPrepareTime: L "prep " & v & " " & E()
    v = perf.GetBumperLength: L "bump " & v & " " & E()
    perf.SetPrepareTime 500: v = perf.GetPrepareTime: L "prep " & v & " " & E()
    v = perf.GetLatencyTime: L "latency " & (v > 0) & " " & E()
    v = perf.GetQueueTime: L "queue " & (v > 0) & " " & E()
    v = perf.GetClockTime: L "clock " & (v > 0) & " " & E()
    v = perf.GetMusicTime: L "music " & (v >= 0) & " " & E()
    L "ports " & perf.GetPortCount & " " & E()
    For u = 1 To perf.GetPortCount
        s = perf.GetPortName(u)
        L "  port " & u & " " & (Len(s) > 0) & " " & E()
    Next
    perf.SetPort -1, 1: L "setport " & E()
    Dim ts As DMUS_TIMESIGNATURE
    perf.GetTimeSig perf.GetMusicTime, u, ts: L "timesig " & ts.beatsPerMeasure & "/" & ts.beat & " grids " & ts.gridsPerBeat & " " & E()
    d = perf.GetTempo(perf.GetMusicTime, u): L "gettempo " & d & " " & E()
    Set st = perf.PlaySegment(seg, 0, 0)
    Sleep 300
    perf.GetTimeSig perf.GetMusicTime, u, ts: L "timesig " & ts.beatsPerMeasure & "/" & ts.beat & " grids " & ts.gridsPerBeat & " " & E()
    d = perf.GetTempo(perf.GetMusicTime, u): L "gettempo " & d & " " & E()
    perf.SendMIDIPMSG 0, 0, 0, &H90, 60, 100: L "midi " & E()
    Dim n As DMUS_NOTE_PMSG
    n.midiValue = 64: n.velocity = 100: n.mtDuration = 768: n.flags = DMUS_NOTEF_NOTEON
    perf.SendNotePMSG 0, 0, 1, n: L "note " & E()
    perf.SendPatchPMSG 0, 0, 2, 40, 0, 0: L "patch " & E()
    perf.SendTempoPMSG 0, 0, 100: L "tempopmsg " & E()
    Sleep 100
    d = perf.GetTempo(perf.GetMusicTime, u): L "gettempo " & d & " " & E()
    perf.Stop Nothing, Nothing, 0, 0
    Dim c As DirectMusicSegment
    Set c = seg.Clone(0, 3072): L "clone " & E() & " " & c.GetLength
    Set c = seg.Clone(1536, 0): L "clone2 " & E() & " " & c.GetLength
    perf.Reset 0: L "reset " & E()
    perf.CloseDown: L "closedown " & E()
    v = perf.GetMasterVolume: L "after " & v & " " & E()
    L "end"
    Close #fo
End Sub
