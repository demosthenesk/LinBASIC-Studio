Attribute VB_Name = "M"
' Phase 20.3 rd37: DirectMusic of DirectX 7 - the notifications of segments played one after another, Download
' without the automatic download, PlaySegment with the flags of the boundaries, GetSegmentState, the music time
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
Sub Notes(perf As DirectMusicPerformance, tag As String)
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
    Dim ld As DirectMusicLoader, seg As DirectMusicSegment, perf As DirectMusicPerformance, st As DirectMusicSegmentState
    Set ld = dx.DirectMusicLoaderCreate()
    Set seg = ld.LoadSegment(App.Path & "\t36.mid")
    Set perf = dx.DirectMusicPerformanceCreate()
    perf.Init Nothing, 0
    perf.SetPort -1, 1
    seg.Download perf
    L "download " & E()
    seg.Download perf
    L "download2 " & E()
    perf.AddNotificationType DMUS_NOTIFY_ON_SEGMENT
    perf.AddNotificationType DMUS_NOTIFY_ON_PERFORMANCE
    seg.SetLength 1536
    Set st = perf.PlaySegment(seg, 0, 0)
    Wait 1600
    Notes perf, "one"
    Set st = perf.PlaySegment(seg, 0, 0)
    Wait 1600
    Notes perf, "two"
    seg.SetRepeats 1
    Set st = perf.PlaySegment(seg, 0, 0)
    Wait 2600
    Notes perf, "repeat"
    seg.SetRepeats 0
    Dim s2 As DirectMusicSegmentState
    Set st = perf.PlaySegment(seg, 0, 0)
    Wait 200
    Set s2 = perf.PlaySegment(seg, DMUS_SEGF_MEASURE, 0)
    L "queued " & E() & " " & (s2.GetStartTime - st.GetStartTime)
    Wait 3800
    Notes perf, "measure"
    Set st = perf.PlaySegment(seg, 0, 0)
    Wait 200
    L "state " & (perf.GetSegmentState(perf.GetMusicTime) Is Nothing) & " " & E()
    perf.Stop Nothing, Nothing, 0, 0
    Wait 200
    Notes perf, "stopall"
    perf.RemoveNotificationType DMUS_NOTIFY_ON_SEGMENT
    Set st = perf.PlaySegment(seg, 0, 0)
    Wait 1700
    Notes perf, "removed"
    seg.Unload perf
    L "unload " & E()
    seg.Unload perf
    L "unload2 " & E()
    perf.CloseDown
    L "end"
    Close #fo
End Sub
