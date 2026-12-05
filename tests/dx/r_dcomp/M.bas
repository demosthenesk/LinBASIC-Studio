Attribute VB_Name = "M"
' r_dcomp - the composer of DirectMusic 8 (Phase 20.10): templates of shapes, segments of them with our chord maps
' and style (mkdm.py; ca and cb have loops: with msvcrt's srand before each segment the composition is the same in
' each run, and these seeds never send dmcompos round a loop - cc has none), ChangeChordMap, the transitions, the
' commands and groove levels of a composed segment playing.
' The rand of msvcrt that dmcompos draws: seeded after the composer is made and before each segment (ours:
' LINBASIC_DM_SEED, test.txt; ComposeSegmentFromTemplate of Windows seeds it again with the time when it is done).
Option Explicit
Private Declare Sub srand Lib "msvcrt" (ByVal seed As Long)
Dim dx As New DirectX8
Sub P(s As String)
    Dim f As Integer: f = FreeFile
    Open App.Path & "\out.txt" For Append As #f: Print #f, s: Close #f
End Sub
Function NewC() As DirectMusicComposer8
    On Error Resume Next                         ' (ours: no msvcrt's srand to call - LINBASIC_DM_SEED)
    Set NewC = dx.DirectMusicComposerCreate
    srand 2048: Err.Clear
End Function
Function Seg(C As DirectMusicComposer8, sty As DirectMusicStyle8, t As DirectMusicSegment8, act As Integer, cm As DirectMusicChordMap8, nm As String) As DirectMusicSegment8
    On Error Resume Next
    Dim s As DirectMusicSegment8
    srand 2048: Err.Clear                        ' (one composer: a second one of dx8vb ends the program)
    Set s = C.ComposeSegmentFromTemplate(sty, t, act, cm)
    If s Is Nothing Then P nm & " " & Hex(Err.Number) & " Nothing" Else P nm & " " & Hex(Err.Number) & " len " & s.GetLength
    Err.Clear
    Set Seg = s
End Function
Sub Main()
    On Error Resume Next
    Dim L As DirectMusicLoader8, sty As DirectMusicStyle8, ca As DirectMusicChordMap8, cb As DirectMusicChordMap8, cc As DirectMusicChordMap8, C As DirectMusicComposer8
    Dim s1 As DirectMusicSegment8, s2 As DirectMusicSegment8, s3 As DirectMusicSegment8, tr As DirectMusicSegment8
    Dim t(5) As DirectMusicSegment8
    Dim perf As DirectMusicPerformance8, st As DirectMusicSegmentState8, i As Integer, k As Long, t0 As Long
    Set L = dx.DirectMusicLoaderCreate
    Set sty = L.LoadStyle(App.Path & "\cs.sty")
    Set ca = L.LoadChordMap(App.Path & "\ca.cdm")
    Set cb = L.LoadChordMap(App.Path & "\cb.cdm")
    Set cc = L.LoadChordMap(App.Path & "\cc.cdm")
    P "load " & Hex(Err.Number) & " " & (sty Is Nothing) & " " & (ca Is Nothing) & " " & (cb Is Nothing): Err.Clear
    P "scale " & Hex(ca.GetScale) & " " & Hex(cb.GetScale): Err.Clear
    Set C = NewC
    Set t(0) = C.ComposeTemplateFromShape(8, 1, False, False, 1): P "t0 " & Hex(Err.Number): Err.Clear
    Set t(1) = C.ComposeTemplateFromShape(6, 7, True, True, 2): P "t1 " & Hex(Err.Number): Err.Clear
    Set t(2) = C.ComposeTemplateFromShape(33, 8, True, True, 1): P "t2 " & Hex(Err.Number): Err.Clear
    Set t(3) = C.ComposeTemplateFromShape(16, 5, False, True, 3): P "t3 " & Hex(Err.Number): Err.Clear
    Set t(4) = C.ComposeTemplateFromShape(0, 1, False, False, 1): P "t4 " & Hex(Err.Number) & " " & (t(4) Is Nothing): Err.Clear
    Set t(5) = C.ComposeTemplateFromShape(2, 1, True, True, 2): P "t5 " & Hex(Err.Number) & " " & (t(5) Is Nothing): Err.Clear
    For i = 0 To 3
        P "tlen " & i & " " & t(i).GetLength
    Next
    Set s1 = Seg(C, sty, t(0), 1, ca, "s1")
    Set s2 = Seg(C, sty, t(1), 2, cb, "s2")
    Set s3 = Seg(C, sty, t(2), 0, ca, "s3")
    Set tr = Seg(C, sty, t(3), 3, cb, "s4")
    Set tr = Seg(C, sty, t(1), 2, cc, "s5")
    Set tr = Seg(C, Nothing, t(0), 1, cc, "nostyle")
    Set tr = Seg(C, sty, t(0), 1, Nothing, "nomap")
    Set tr = Seg(C, sty, Nothing, 1, cc, "notemplate")
    P "s1 " & (s1 Is Nothing) & " s3 " & (s3 Is Nothing)
    C.ChangeChordMap s3, True, cb: P "change3 " & Hex(Err.Number): Err.Clear
    C.ChangeChordMap s1, False, cb: P "change1f " & Hex(Err.Number): Err.Clear
    C.ChangeChordMap s1, True, cb: P "change1 " & Hex(Err.Number): Err.Clear
    C.ChangeChordMap s2, False, ca: P "change2 " & Hex(Err.Number): Err.Clear
    C.ChangeChordMap t(0), True, cb: P "change template " & Hex(Err.Number): Err.Clear
    C.ChangeChordMap s1, True, Nothing: P "change nomap " & Hex(Err.Number): Err.Clear
    For i = 0 To 2
        Set tr = Nothing
        Set tr = C.ComposeTransition(s1, s2, 768 * 4, i, 0, ca)
        P "trans cmd " & i & " " & Hex(Err.Number) & " " & (tr Is Nothing): Err.Clear
    Next
    Set tr = Nothing
    Set tr = C.ComposeTransition(Nothing, s2, 0, 1, 0, ca)
    P "trans from nothing " & Hex(Err.Number) & " " & (tr Is Nothing): Err.Clear
    ' (its segment: dmcompos answers S_OK and no segment, dx8vb an object that ends the program when it is used)
    Set tr = Nothing
    Set tr = C.ComposeTransition(s1, Nothing, 0, 1, 0, ca)
    P "trans to nothing " & Hex(Err.Number) & " " & (tr Is Nothing): Err.Clear
    Set perf = dx.DirectMusicPerformanceCreate
    Dim ap As DMUS_AUDIOPARAMS
    perf.InitAudio 0, DMUS_AUDIOF_ALL, ap, Nothing, DMUS_APATH_SHARED_STEREOPLUSREVERB, 64: P "init " & Hex(Err.Number): Err.Clear
    i = perf.GetCommand(0, 0): P "cmd before " & Hex(Err.Number): Err.Clear
    Set st = perf.PlaySegmentEx(s2, 0, 0): P "play " & Hex(Err.Number): Err.Clear
    t0 = st.GetStartTime: Err.Clear
    For k = 0 To 5
        P "m" & k & " cmd " & perf.GetCommand(t0 + k * 3072 + 10, 0) & " groove " & perf.GetGrooveLevel(t0 + k * 3072 + 10, 0) & " " & Hex(Err.Number): Err.Clear
    Next
    Set tr = Nothing
    Set tr = C.AutoTransition(perf, s1, 1, 0, ca)
    P "auto " & Hex(Err.Number) & " " & (tr Is Nothing): Err.Clear
    perf.StopEx s2, 0, 0
    perf.CloseDown
    P "done"
End Sub
